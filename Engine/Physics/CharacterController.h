#pragma once
#include "Engine/Core/Component.h"
#include "Engine/Physics/Physics.h"

/** @brief キャラクターコントローラーのコールバックを処理するクラス */
class CharacterControllerCallback : public physx::PxUserControllerHitReport
{
public:
	CharacterControllerCallback(class CharacterController* controller) : controller(controller) {}


	void onShapeHit(const physx::PxControllerShapeHit& hit) override;

	void onControllerHit(const physx::PxControllersHit& hit) override {}

	void onObstacleHit(const physx::PxControllerObstacleHit& hit) override {}

private:
	class CharacterController* controller = nullptr;
};


class CharacterController : public Component
{
	C_REFLECT(CharacterController)
public:
	CharacterController() = default;
	~CharacterController() override = default;

	void OnEnable() override;
	void OnDisable() override;
	void OnDestroy() override;
	void OnTransformChanged() override;

	void FixedUpdate(float fixedDeltaTime) override;

	/** @brief キャラクターコントローラーのコールバックを取得する。*/
	CharacterControllerCallback* GetCallback();

	/** @brief 物理エンジンの状態と同期する。*/
	void SyncWithPhysics();
	
	C_FUNCTION()
	void Move(const Vector3& displacement);

	C_FUNCTION()
	bool IsGrounded() const;

	C_FUNCTION()
	Vector3 GetCenter() const;

public:

	C_FUNCTION()
	float GetRadius() const { return radius; }
	C_FUNCTION()
	void SetRadius(float r) { radius = r; MarkNeedSync(); }
	C_FUNCTION()
	float GetHeight() const { return height; }
	C_FUNCTION()
	void SetHeight(float h) { height = h; MarkNeedSync(); }
	C_FUNCTION()
	float GetStepOffset() const { return stepOffset; }
	C_FUNCTION()
	void SetStepOffset(float offset) { stepOffset = offset; MarkNeedSync(); }
	C_FUNCTION()
	float GetSlopeLimit() const { return slopeLimit; }
	C_FUNCTION()
	void SetSlopeLimit(float limit) { slopeLimit = limit; MarkNeedSync(); }
	C_FUNCTION()
	float GetContactOffset() const { return contactOffset; }
	C_FUNCTION()
	void SetContactOffset(float offset) { contactOffset = offset; MarkNeedSync(); }

private:

	/** @brief キャラクターコントローラーの半径。*/
	C_PROPERTY(CurryEngine::PropertyAttributes::Getter("GetRadius"), CurryEngine::PropertyAttributes::Setter("SetRadius"))
	float radius{ 0.5f };
	/** @brief キャラクターコントローラーの高さ。*/
	C_PROPERTY(CurryEngine::PropertyAttributes::Getter("GetHeight"), CurryEngine::PropertyAttributes::Setter("SetHeight"))
	float height{ 2.0f };

	/** @brief キャラクターコントローラーの段差を乗り越える際のオフセット。*/
	C_PROPERTY(CurryEngine::PropertyAttributes::Getter("GetStepOffset"), CurryEngine::PropertyAttributes::Setter("SetStepOffset"), CurryEngine::PropertyAttributes::Range(0.0f, 1.0f), CurryEngine::PropertyAttributes::Format("%.2f"))
	float stepOffset{ 0.3f };
	/** @brief キャラクターコントローラーの傾斜角度制限。*/
	C_PROPERTY(CurryEngine::PropertyAttributes::Getter("GetSlopeLimit"), CurryEngine::PropertyAttributes::Setter("SetSlopeLimit"), CurryEngine::PropertyAttributes::Range(0.0f, 90.0f), CurryEngine::PropertyAttributes::Format("%.2f"))
	float slopeLimit{ 45.0f };
	/** @brief キャラクターコントローラーの接触判定のオフセット。*/
	C_PROPERTY(CurryEngine::PropertyAttributes::Getter("GetContactOffset"), CurryEngine::PropertyAttributes::Setter("SetContactOffset"), CurryEngine::PropertyAttributes::Range(0.000001f, 1000000.0f), CurryEngine::PropertyAttributes::Format("%.6f"))
	float contactOffset{ 0.02f };

private:

	void ReleaseController();

	CharacterControllerHandle controllerHandle = 0;

	CharacterControllerCallback callback{ this };

	void MarkNeedSync() { m_needSync = true; }
	bool m_needSync = false; // 物理エンジンとの状態同期が必要か
};
