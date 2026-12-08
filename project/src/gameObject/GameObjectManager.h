#pragma once

#include <vector>
#include <memory>
#include <string>
#include <algorithm>
#include <type_traits>

#include "GameObject.h"
#include "Bullet.h"
#include "Enemy.h"
#include "EnemyBullet.h"
#include "Item.h"
#include "Player.h"

#ifdef _DEBUG
#include "../../externals/imgui/imgui/imgui.h"
#endif

class GameObjectManager {
public:
	static GameObjectManager& GetInstance() {
		static GameObjectManager instance;
		return instance;
	}

	void Initialize(EngineCommon* engineCommon) { engineCommon_ = engineCommon; }

	// Creates and takes ownership of a new GameObject (or a subclass of it, e.g. Player/Bullet).
	// Extra constructor args (if any) are forwarded to T's constructor.
	template<typename T = GameObject, typename... Args>
	T* CreateGameObject(const std::string& name, Model* model, Args&&... args) {
		static_assert(std::is_base_of<GameObject, T>::value, "T must derive from GameObject");

		auto gameObject = std::make_unique<T>(std::forward<Args>(args)...);
		gameObject->Initialize(engineCommon_, model);
		gameObject->SetName(name);
		gameObject->SetID(nextID_++);

		T* raw = gameObject.get();

		pendingGameObjects_.push_back(std::move(gameObject));
		return raw;
	}

	void Update(float deltaTime, const Matrix4x4& viewProjectionMatrix) {
		// Remove anything flagged for destruction before updating/drawing the rest.
		RemoveDestroyed();

		for (auto& gameObject : gameObjects_) {
			if (gameObject->IsActive()) {
				gameObject->Update(deltaTime);
				// The camera's view-projection matrix can change every frame even when
				// this object's own transform doesn't (e.g. moving the debug camera).
				// UpdateTransform() only recomputes the WVP buffer when isTransformDirty_
				// is set, so force it here to keep rendering in sync with the camera.
				gameObject->UpdateHitFlash(deltaTime);
				gameObject->MarkTransformDirty();
				gameObject->UpdateTransform(viewProjectionMatrix);
			}
		}

		ProcessBulletEnemyCollisions();
		ProcessItemPickups();
		ProcessEnemyBulletPlayerCollisions();
		RemoveDestroyed();

		// Merge in any GameObjects created during this update pass (e.g. bullets
		// spawned by the player). Doing this after the loop avoids mutating
		// gameObjects_ while it is being iterated above.
		if (!pendingGameObjects_.empty()) {
			for (auto& gameObject : pendingGameObjects_) {
				gameObject->SetVisible(true);
				gameObject->UpdateTransform(viewProjectionMatrix);
			}
			gameObjects_.insert(gameObjects_.end(),
				std::make_move_iterator(pendingGameObjects_.begin()),
				std::make_move_iterator(pendingGameObjects_.end()));
			pendingGameObjects_.clear();
		}
	}

	void Draw() {
		for (auto& gameObject : gameObjects_) {
			if (gameObject->IsVisible()) {
				gameObject->Draw();
			}
		}
	}

	GameObject* Find(const std::string& name) {
		auto it = std::find_if(gameObjects_.begin(), gameObjects_.end(),
			[&](const std::unique_ptr<GameObject>& go) { return go->GetName() == name; });
		if (it != gameObjects_.end()) {
			return it->get();
		}

		// Also check objects created this frame that haven't been merged in yet.
		auto pendingIt = std::find_if(pendingGameObjects_.begin(), pendingGameObjects_.end(),
			[&](const std::unique_ptr<GameObject>& go) { return go->GetName() == name; });
		return pendingIt != pendingGameObjects_.end() ? pendingIt->get() : nullptr;
	}

	GameObject* Find(int id) {
		auto it = std::find_if(gameObjects_.begin(), gameObjects_.end(),
			[&](const std::unique_ptr<GameObject>& go) { return go->GetID() == id; });
		if (it != gameObjects_.end()) {
			return it->get();
		}

		// Also check objects created this frame that haven't been merged in yet.
		auto pendingIt = std::find_if(pendingGameObjects_.begin(), pendingGameObjects_.end(),
			[&](const std::unique_ptr<GameObject>& go) { return go->GetID() == id; });
		return pendingIt != pendingGameObjects_.end() ? pendingIt->get() : nullptr;
	}

	void Clear() {
		gameObjects_.clear();
		pendingGameObjects_.clear();
		nextID_ = 1;
	}

	size_t GetCount() const { return gameObjects_.size() + pendingGameObjects_.size(); }

	const std::vector<std::unique_ptr<GameObject>>& GetGameObjects() const { return gameObjects_; }

#ifdef _DEBUG
	void DrawImGuiWindow() {
		ImGui::Begin("GameObject Manager");
		ImGui::Text("Count: %zu", gameObjects_.size());
		ImGui::Separator();

		for (auto& gameObject : gameObjects_) {
			// Unique ID per object avoids ImGui ID collisions when names repeat.
			ImGui::PushID(gameObject.get());

			std::string label = gameObject->GetName() + (gameObject->IsActive() ? "" : " (inactive)");
			if (ImGui::TreeNode(label.c_str())) {
				bool isActive = gameObject->IsActive();
				if (ImGui::Checkbox("Active", &isActive)) {
					gameObject->SetActive(isActive);
				}

				Transform transform = gameObject->GetTransform();
				bool changed = false;
				changed |= ImGui::DragFloat3("Position", &transform.translation.x, 0.1f);
				changed |= ImGui::DragFloat3("Rotation", &transform.rotation.x, 0.01f);
				changed |= ImGui::DragFloat3("Scale", &transform.scale.x, 0.01f);
				if (changed) {
					gameObject->SetTransform(transform);
				}
				ImGui::Text(" ");
				changed = false;
				Transform transform2 = gameObject->GetDrawOffset();
				changed |= ImGui::DragFloat3("Position offset", &transform2.translation.x, 0.1f);
				changed |= ImGui::DragFloat3("Rotation offset", &transform2.rotation.x, 0.01f);
				changed |= ImGui::DragFloat3("Scale offset", &transform2.scale.x, 0.01f);
				if (changed) {
					gameObject->SetDrawOffset(transform2);
				}
				ImGui::Text(" ");
				bool showCollider = gameObject->GetShowCollider();
				ImGui::Checkbox("Show Collider", &showCollider);
				gameObject->SetShowCollider(showCollider);
				float radius = gameObject->GetCollider().radius;
				ImGui::DragFloat("Collider Radius", &radius, 0.1f, 0.0f, 100.0f);
				gameObject->SetColliderRadius(radius);

				if (ImGui::Button("Destroy")) {
					gameObject->Destroy();
				}

				ImGui::TreePop();
			}

			ImGui::PopID();
		}

		ImGui::End();
	}
#endif
private:
	GameObjectManager() = default;
	GameObjectManager(const GameObjectManager&) = delete;
	GameObjectManager& operator=(const GameObjectManager&) = delete;

	void RemoveDestroyed() {
		gameObjects_.erase(
			std::remove_if(gameObjects_.begin(), gameObjects_.end(),
				[](const std::unique_ptr<GameObject>& go) { return go->IsDestroyed(); }),
			gameObjects_.end());
	}

	// Player picks up Items on contact; grants an orbiting spare bullet (up to the player's cap).
	void ProcessItemPickups() {
		Player* player = nullptr;
		for (auto& gameObject : gameObjects_) {
			if (gameObject->GetName() == "Player" && !gameObject->IsDestroyed()) {
				player = dynamic_cast<Player*>(gameObject.get());
				break;
			}
		}
		if (player == nullptr) {
			return;
		}

		for (auto& itemObj : gameObjects_) {
			if (itemObj->IsDestroyed() || !itemObj->IsActive()) {
				continue;
			}
			Item* item = dynamic_cast<Item*>(itemObj.get());
			if (item == nullptr) {
				continue;
			}

			float distance = (item->GetPosition() - player->GetPosition()).Length();
			float contactDistance = item->GetCollider().radius + player->GetCollider().radius;
			if (distance <= contactDistance) {
				if (player->AddOrbitingBullet(item->GetType())) {
					item->Destroy();
				}
			}
		}
	}

	// One bullet can pierce multiple enemies but cannot hit the same enemy twice.
	void ProcessBulletEnemyCollisions() {
		for (auto& bulletObj : gameObjects_) {
			if (bulletObj->IsDestroyed() || !bulletObj->IsActive()) {
				continue;
			}
			Bullet* bullet = dynamic_cast<Bullet*>(bulletObj.get());
			if (bullet == nullptr) {
				continue;
			}

			for (auto& enemyObj : gameObjects_) {
				if (enemyObj->IsDestroyed() || !enemyObj->IsActive()) {
					continue;
				}
				Enemy* enemy = dynamic_cast<Enemy*>(enemyObj.get());
				if (enemy == nullptr || enemy->IsSpawning() || enemy->IsDead() || enemy->IsDying()) {
					continue;
				}
				if (bullet->HasHit(enemy->GetID())) {
					continue;
				}

				float distance = (bullet->GetPosition() - enemy->GetPosition()).Length();
				float contactDistance = bullet->GetCollider().radius + enemy->GetCollider().radius;
				if (distance <= contactDistance) {
					bullet->MarkHit(enemy->GetID());
					bullet->Flash({ 1.0f, 1.0f, 0.4f, 1.0f }, 0.15f);
					enemy->TakeDamage(bullet->GetDamage());
					engineCommon_->PlayAudio("hit");

					if (bullet->GetType() == 1) {
						// spawn 4 normal bullets in a circle pattern
						Vector3 bulletPos = bullet->GetPosition();
						for (int i = 0; i < 4; ++i) {
							float angle = i * (3.14159265358979323846f / 2.0f); // 90 degrees apart
							Vector3 dir{ std::sin(angle), 0.0f, std::cos(angle) };
							float rotationY = std::atan2(dir.x, dir.z);
							Bullet* extraBullet = GameObjectManager::GetInstance().CreateGameObject<Bullet>("Bullet", bullet->GetModel());
							extraBullet->Setup(bulletPos, dir, rotationY);
							extraBullet->SetVisible(true);
						}
						bullet->Destroy(); // destroy the special bullet after spawning extras
					
					}
				}
			}
		}

		for (auto& enemyObj : gameObjects_) {
			if (enemyObj->IsDestroyed() || !enemyObj->IsActive()) {
				continue;
			}
			Enemy* enemy = dynamic_cast<Enemy*>(enemyObj.get());
			if (enemy == nullptr || enemy->IsSpawning() || enemy->IsDead() || enemy->IsDying()) {
				continue;
			}
			for (auto& enemyObj2 : gameObjects_) {
				if (enemyObj2->IsDestroyed() || !enemyObj2->IsActive()) {
					continue;
				}
				Enemy* enemy2 = dynamic_cast<Enemy*>(enemyObj2.get());
				if (enemy2 == nullptr || enemy2->IsSpawning() || enemy2->IsDead() || enemy2->IsDying()) {
					continue;
				}
				float distance = (enemy2->GetPosition() - enemy->GetPosition()).Length();
				float contactDistance = enemy2->GetCollider().radius + enemy->GetCollider().radius;
				if (distance <= contactDistance) {
					enemy2->Push(enemy);
					enemy->Push(enemy2);
				}

			}
		}
	}

	// EnemyBullets (fired by Shooting-type enemies) damage the Player on contact.
	void ProcessEnemyBulletPlayerCollisions() {
		Player* player = nullptr;
		for (auto& gameObject : gameObjects_) {
			if (gameObject->GetName() == "Player" && !gameObject->IsDestroyed()) {
				player = dynamic_cast<Player*>(gameObject.get());
				break;
			}
		}
		if (player == nullptr) {
			return;
		}

		for (auto& bulletObj : gameObjects_) {
			if (bulletObj->IsDestroyed() || !bulletObj->IsActive()) {
				continue;
			}
			EnemyBullet* bullet = dynamic_cast<EnemyBullet*>(bulletObj.get());
			if (bullet == nullptr) {
				continue;
			}

			float distance = (bullet->GetPosition() - player->GetPosition()).Length();
			float contactDistance = bullet->GetCollider().radius + player->GetCollider().radius;
			if (distance <= contactDistance) {
				player->TakeDamage(bullet->GetDamage());
				bullet->Destroy();
			}
		}
	}

	EngineCommon* engineCommon_ = nullptr;
	std::vector<std::unique_ptr<GameObject>> gameObjects_;

	std::vector<std::unique_ptr<GameObject>> pendingGameObjects_;
	int nextID_ = 1; // unique ID assigned to each GameObject upon creation
};