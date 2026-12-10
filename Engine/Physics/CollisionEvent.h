#pragma once
#include "Engine/Core/Reflection/Meta.h"
#include "Engine/Core/Math/Vector3.h"
class GameObject;
class Collider;


/** @brief 接触点の情報 を格納する構造体 */
struct ContactPoint
{
	Vector3 point; // 接触点の位置
	Vector3 normal;   //　接触点の法線ベクトル
	float separation; // 接触点でのコライダーの距離
	Collider* thisCollider; // 自身のコライダ
	Collider* otherCollider; // 衝突相手のコライダ
};


/** @brief 衝突イベントの情報を格納する構造体 */
struct CollisionInfo
{
	GameObject* self; // 自身のGameObject
	Collider* selfCollider; // 自身のコライダー
	GameObject* other; // 衝突相手のGameObject
	Collider* otherCollider; // 衝突相手のコライダー

	std::vector<ContactPoint> contacts; // 複数の接触点の情報を格納する配列
	Vector3 impulse; // 衝突を解決するために互いのコライダに加えられた合計の衝撃量（ベクトル）
};

/** @brief トリガーイベントの情報を格納する構造体 */
struct TriggerInfo
{
	GameObject* self; // 自身のGameObject
	Collider* selfCollider; // 自身のコライダー
	GameObject* other; // トリガー相手のGameObject
	Collider* otherCollider; // トリガー相手のコライダー
};

/** @brief キャラクターコントローラーの衝突イベントの情報を格納する構造体 */
struct ControllerColliderHitInfo
{
	GameObject* self; // 自身のGameObject
	GameObject* other; // 衝突相手のGameObject
	Collider* otherCollider; // 衝突相手のコライダー
	Vector3 point; // 衝突点の位置
	Vector3 normal; // 衝突面の法線
};

/** @brief 衝突イベントのコールバックを処理するインターフェースクラス */
class ICollisionEventCallback
{
	C_REFLECT(ICollisionEventCallback)
public:
	/**
	 * @brief 衝突イベントのコールバック関数
	 * @param collisionInfo 衝突イベントの情報を格納する構造体への参照
	 */
	virtual void OnCollisionEnter(const CollisionInfo& collisionInfo) {}
	/**
	 * @brief 衝突イベントのコールバック関数
	 * @param collisionInfo 衝突イベントの情報を格納する構造体への参照
	 */
	virtual void OnCollisionStay(const CollisionInfo& collisionInfo) {}
	/**
	 * @brief 衝突イベントのコールバック関数
	 * @param collisionInfo 衝突イベントの情報を格納する構造体への参照
	 */
	virtual void OnCollisionExit(const CollisionInfo& collisionInfo) {}
};

/** @brief トリガーイベントのコールバックを処理するインターフェースクラス */
class ITriggerEventCallback
{
	C_REFLECT(ITriggerEventCallback)
public:

	/**
	 * @brief トリガーイベントのコールバック関数
	 * @param triggerInfo トリガーイベントの情報を格納する構造体への参照
	 */
	virtual void OnTriggerEnter(const TriggerInfo& triggerInfo) {}

	/**
	 * @brief トリガーイベントのコールバック関数
	 * @param triggerInfo トリガーイベントの情報を格納する構造体への参照
	 */
	virtual void OnTriggerStay(const TriggerInfo& triggerInfo) {}

	/**
	 * @brief トリガーイベントのコールバック関数
	 * @param triggerInfo トリガーイベントの情報を格納する構造体への参照
	 */
	virtual void OnTriggerExit(const TriggerInfo& triggerInfo) {}
};

/** @brief キャラクターコントローラーの衝突イベントのコールバックを処理するインターフェースクラス */
class IControllerColliderHitEventCallback
{
	C_REFLECT(IControllerColliderHitEventCallback)
public:
	/**
	 * @brief キャラクターコントローラーの衝突イベントのコールバック関数
	 * @param hitInfo キャラクターコントローラーの衝突イベントの情報を格納する構造体への参照
	 */
	virtual void OnControllerColliderHit(const ControllerColliderHitInfo& hitInfo) {}
};
