#pragma once

#include <vector>
#include <memory>
#include <string>
#include <algorithm>
#include <type_traits>

#include "GameObject.h"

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
				gameObject->MarkTransformDirty();
				gameObject->UpdateTransform(viewProjectionMatrix);
			}
		}

		// Merge in any GameObjects created during this update pass (e.g. bullets
		// spawned by the player). Doing this after the loop avoids mutating
		// gameObjects_ while it is being iterated above.
		if (!pendingGameObjects_.empty()) {
			for (auto& gameObject : pendingGameObjects_) {
				gameObject->setIsVisible(true);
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

	void Clear() {
		gameObjects_.clear();
		pendingGameObjects_.clear();
	}

	size_t GetCount() const { return gameObjects_.size() + pendingGameObjects_.size(); }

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

	EngineCommon* engineCommon_ = nullptr;
	std::vector<std::unique_ptr<GameObject>> gameObjects_;

	std::vector<std::unique_ptr<GameObject>> pendingGameObjects_;
};