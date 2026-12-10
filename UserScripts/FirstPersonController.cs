using CurryEngine;
using CurryEngine.Math;

public class FirstPersonController : Behaviour
{
    [SerializeField] Transform neck;
    public float speed = 0.0f;
    public float acceleration = 5.0f;

    public float gravity = 120f;
    public float jumpForce = 60.0f;
    public int maxJumpCount = 2;

    [SerializeField] Transform launchPoint;
    [SerializeField] PrefabReference projectilePrefab;

    Animator? animator;
    Vector2 prevInput = Vector2.zero;
    private float rotationX = 0.0f;

    private CharacterController? characterController;
    private Vector3 moveDirection;
    private Vector3 velocity;
    private int jumpCount = 0;
    // Start is called before the first frame update
    public override void Start()
    {
        animator = GetComponent<Animator>();
        characterController = GetComponent<CharacterController>();

        // カーソルを非表示にしてロックする
        Input.SetShouldLockCursorOnFocus(true);
    }

    // Update is called once per frame
    public override void Update()
    {
        Camera mainCamera = Camera.main!;
        if (mainCamera != null)
        {
            // Get the mouse delta
            Vector2 mouseDelta = Input.MouseDelta;
            // Rotate the camera based on the mouse delta
            float sensitivity = 0.1f;
            float yaw = mouseDelta.x * sensitivity;
            // Apply rotation to the camera
            transform.Rotate(transform.up, yaw, Space.World);

            rotationX += mouseDelta.y * sensitivity;
            rotationX = Mathf.Clamp(rotationX, -90f, 90f);
            neck.localRotation = Quaternion.Euler(rotationX, 0f, 0f);
        }
        else
        {
            Debug.LogWarning("PlayerController: Main camera not found.");
            return;
        }

        Vector2 input = Input.GetAxis(GamepadStick.LeftStick);

        Vector3 cameraForward = transform.forward;
        Vector3 cameraRight = transform.right;
        Vector3 direction = cameraForward * input.y + cameraRight * input.x;
        direction.y = 0f; // 水平方向のみに制限
        if (mainCamera == null)
        {
            Debug.LogWarning("PlayerController: Main camera not found. Using default forward direction.");
        }

        // 移動処理
        if (animator != null)
        {
            if (animator.GetCurrentStateIndex() != animator.GetStateIndexFromName("Attack"))
            {
                bool isRunning = Input.GetKey(KeyCode.LeftShift);
                speed = direction.magnitude * acceleration;
                if (isRunning)
                {
                    speed *= 2.0f; // Double the speed when running
                }
                
                {
                    transform.Translate(direction.normalized * speed * Time.DeltaTime);
                }
            }
            else
            {
                speed = 0.0f;
            }
        }

        // CharacterControllerを使用して移動する場合
        if (characterController != null)
        {
            Vector3 movement = direction.normalized * speed;
            moveDirection.x = movement.x;
            moveDirection.z = movement.z;

            if (characterController.IsGrounded())
            {
                moveDirection.y = 0f; // 水平方向のみに制限
                velocity.y = 0f; // 速度をリセット
                jumpCount = 0; // ジャンプ回数をリセット
            }
            if (Input.GetKeyDown(KeyCode.Space))
            {
                if (jumpCount < maxJumpCount) // ジャンプ回数が最大値未満の場合
                {
                    velocity.y = jumpForce; // 上方向の速度を設定
                    jumpCount++; // ジャンプ回数を増加
                }
            }

            velocity.y -= gravity * Time.DeltaTime;
            moveDirection.y = velocity.y;
            characterController.Move(moveDirection * Time.DeltaTime);
        }

        // 回転処理
        if (direction != Vector3.zero)
        {
            Vector3 forward = cameraForward;
            //Vector3 forward = direction;
            forward.y = 0f; // 水平方向のみに制限
            Quaternion targetRotation = Quaternion.LookRotation(forward);
            transform.rotation = Quaternion.Slerp(transform.rotation, targetRotation, Time.DeltaTime * 5f);
        }

        // 接地判定
        if (TryGetComponent<Rigidbody>(out Rigidbody rigidbody))
        {
            Vector3 velocity = rigidbody.GetVelocity();
            // 下降中のみ接地判定を行う
            if (velocity.y <= 0.0f)
            {
                // 接地判定のためのレイキャスト
                Vector3 origin = transform.position + Vector3.up * 0.1f; // 少し上からレイを飛ばす
                Vector3 directionDown = Vector3.down;
                float maxDistance = 0.25f; // 接地判定の距離
                LayerMask layerMask = LayerMask.NameToLayer("Default"); // 接地判定を行うレイヤーを指定
                if (Physics.Raycast(origin, directionDown, out RaycastHit hitInfo, maxDistance, layerMask))
                {
                    var hitCollider = GetComponentById<Collider>(hitInfo.colliderId);
                    if (hitCollider != null)
                    {
                        //OnGround();
                    }
                    else
                    {
                        Debug.LogWarning("PlayerController: Raycast hit unknown collider with ID " + hitInfo.colliderId);
                    }
                }
            }
        }

        // アニメーションの更新
        if (animator != null)
        {
            animator.SetFloat("Speed", speed);
            animator.SetFloat("InputX", input.x);
            animator.SetFloat("InputY", input.y);
            animator.SetFloat("PrevInputX", prevInput.x);
            animator.SetFloat("PrevInputY", prevInput.y);

            if (Input.GetActionDown("Attack"))
            {
                animator.SetTrigger("AttackTrigger");
            }
            //switch (jumpCount)
            //{
            //    case 0:
            //        {
            //            if (Input.GetKeyDown(KeyCode.Space) || Input.GetKeyDown(GamepadButton.A))
            //            {
            //                if (TryGetComponent<Rigidbody>(out Rigidbody rb))
            //                {
            //                    Vector3 velocity = rb.GetVelocity();
            //                    velocity.y = jumpForce;
            //                    rb.AddForce(velocity, ForceMode.Impulse);
            //                }
            //                animator.SetTrigger("JumpTrigger");
            //                animator.SetBool("Jumping", true);
            //                //animator.CrossFadeInFixedTime("JumpStart", 0.1f);
            //                animator.CrossFadeInFixedTime("Jump", 0.1f);
            //                jumpCount++;
            //                //jumpEffect?.PlayEffect();
            //            }
            //            break;
            //        }
            //    case 1:
            //        {
            //            if (Input.GetKey(KeyCode.Space) || Input.GetKey(GamepadButton.A))
            //            {
            //                hoveringTime += Time.DeltaTime;
            //                if (hoveringTime < maxHoveringTime)
            //                {
            //                    // 少し上昇する
            //                    if (TryGetComponent<Rigidbody>(out Rigidbody rb))
            //                    {
            //                        Vector3 velocity = rb.GetVelocity();
            //                        velocity.y = hoveringForce;
            //                        rb.SetVelocity(velocity);
            //                    }
            //                }
            //            }
            //            break;
            //        }
            //}
        }
        if (input != Vector2.zero)
        {
            prevInput = input;
        }


        // 攻撃
        {
            if (Input.GetKeyDown(KeyCode.MouseLeft))
            {
                if (projectilePrefab && launchPoint != null)
                {
                    GameObject projectile = Instantiate(projectilePrefab);
                    projectile.transform.position = launchPoint.position;
                    projectile.transform.rotation = launchPoint.rotation;
                    if (projectile.TryGetComponent<Rigidbody>(out Rigidbody projectileRigidbody))
                    {
                        float launchForce = 0.5f; // 発射力を調整
                        Vector3 launchDirection = launchPoint.forward; // 発射方向を調整
                        projectileRigidbody.AddForce(launchDirection * launchForce, ForceMode.Impulse);
                    }
                }
            }
        }


    }
}
