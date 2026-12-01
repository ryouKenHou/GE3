#pragma once

#include <string>
#include "EngineCommon.h"
#include "ParticleManager.h"

// Drop-in component: owns one continuously-emitting particle emitter that follows
// whatever position you feed it. Any class (Player, Bullet, Enemy, ...) can just
// hold one of these as a member -- no inheritance, no base-class bloat.
class ParticleTrailComponent {
public:
	~ParticleTrailComponent() {
		Detach();
	}

	// Call once (e.g. in Initialize()/Setup()) to create the emitter.
	void Attach(EngineCommon* engineCommon, const std::string& uniqueName, const EmitterParams& params,
		uint32_t maxParticles = 64, const std::string& textureFilePath = "resources/circle.png") {
		Detach(); // in case Attach() is called more than once

		engineCommon_ = engineCommon;
		emitterName_ = uniqueName;

		EmitterParams p = params;
		p.continuousEmit = true;
		engineCommon_->GetParticleManager().CreateEmitter(emitterName_, maxParticles, p, textureFilePath);
	}

	// Call once per frame from the owner's own Update() to keep the trail glued to it.
	void SyncPosition(const Vector3& position) {
		if (emitterName_.empty() || !engineCommon_) {
			return;
		}
		if (ParticleEmitter* emitter = engineCommon_->GetParticleManager().GetEmitter(emitterName_)) {
			emitter->GetParams().spawnPosition = position;
		}
	}

	void Detach() {
		if (!emitterName_.empty() && engineCommon_) {
			engineCommon_->GetParticleManager().RemoveEmitter(emitterName_);
		}
		emitterName_.clear();
	}

private:
	EngineCommon* engineCommon_ = nullptr;
	std::string emitterName_;
};