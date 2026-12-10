#include "pch.h"
#include "CharacterController.h"
#include "Engine/Core/GameObject.h"

REGISTER_COMPONENT_WITH_ATTRIBUTES(CharacterController, "Physics", ComponentAttributes::ExecuteInEditMode, {})

void CharacterControllerCallback::onShapeHit(const physx::PxControllerShapeHit& hit)
{
	auto* gameObject = controller->GetOwner();
	if (!controller || !gameObject)
		return;

    ControllerColliderHitInfo hitInfo;
    hitInfo.self = gameObject;
	auto otherTransform = reinterpret_cast<Transform*>(hit.shape->getActor()->userData);
	hitInfo.other = otherTransform ? otherTransform->GetOwner() : nullptr;
    hitInfo.otherCollider = reinterpret_cast<Collider*>(hit.shape->userData);
    hitInfo.point = Vector3(hit.worldPos.x, hit.worldPos.y, hit.worldPos.z);
    hitInfo.normal = Vector3(hit.worldNormal.x, hit.worldNormal.y, hit.worldNormal.z);

    // キャラクターコントローラーの衝突イベントを登録しているコンポーネントに通知する
    for (auto* callback : gameObject->GetComponents<IControllerColliderHitEventCallback>())
    {
        callback->OnControllerColliderHit(hitInfo);
    }
}

void CharacterController::OnEnable()
{
    if (controllerHandle != 0)
        return;

    controllerHandle = Physics::CreateCharacterController(this);
    if (controllerHandle == 0)
        LOG_ERROR("Failed to create CharacterController.");

	MarkNeedSync();
}

void CharacterController::OnDisable()
{
    ReleaseController();
}

void CharacterController::OnDestroy()
{
    ReleaseController();
}

void CharacterController::OnTransformChanged()
{
	// Transform が変更された場合、物理エンジンのキャラクターコントローラーの位置を更新する
	Physics::SetCharacterPosition(controllerHandle, GetTransform()->GetWorldPosition());
}

void CharacterController::FixedUpdate(float fixedDeltaTime)
{
    if (controllerHandle == 0)
        return;
    // 物理エンジンの状態を取得して、必要に応じて同期する
    if (m_needSync)
    {
        SyncWithPhysics();
        m_needSync = false;
    }
}

CharacterControllerCallback* CharacterController::GetCallback()
{
    return &callback;
}

void CharacterController::SyncWithPhysics()
{
    if (controllerHandle == 0)
        return;

	// パラメータを物理エンジンに同期する
    Physics::ApplyCharacterControllerSettings(controllerHandle);
}

void CharacterController::ReleaseController()
{
    if (controllerHandle == 0)
        return;

    Physics::DestroyCharacterController(controllerHandle);
    controllerHandle = 0;
}

void CharacterController::Move(const Vector3& displacement)
{
	Physics::MoveCharacterController(controllerHandle, displacement);
}

bool CharacterController::IsGrounded() const
{
    return Physics::IsCharacterGrounded(controllerHandle);
}

Vector3 CharacterController::GetCenter() const
{
    Vector3 center{};
    Physics::GetCharacterCenter(controllerHandle, center);
	return center;
}
