
namespace CurryEngine.Interfaces
{
    /// <summary>
    /// 入力情報を提供するインターフェースです。キー入力やマウス位置の取得など、ユーザーからの入力に関する機能を定義します。
    /// </summary>
    internal interface IInputProvider
    {
        /// <summary>
        /// 指定されたキーが押されたかどうかを取得します。
        /// </summary>
        /// <param name="key"> 取得するキーコード</param>
        /// <returns> 指定されたキーが押された場合は true、そうでない場合は false を返します。</returns>
        public bool GetKeyDown(KeyCode key);
        public bool GetKeyDown(GamepadButton button);

        /// <summary>
        /// 指定されたキーが離されたかどうかを取得します。
        /// </summary>
        /// <param name="key"> 取得するキーコード</param>
        /// <returns> 指定されたキーが離された場合は true、そうでない場合は false を返します。</returns>
        public bool GetKeyUp(KeyCode key);
        public bool GetKeyUp(GamepadButton button);

        /// <summary>
        /// 指定されたキーが押されているかどうかを取得します。
        /// </summary>
        /// <param name="key"> 取得するキーコード</param>
        /// <returns> 指定されたキーが押されている場合は true、そうでない場合は false を返します。</returns>
        public bool GetKey(KeyCode key);
        public bool GetKey(GamepadButton button);

        /// <summary>
        /// 指定されたアクションが押されたかどうかを取得します。
        /// </summary>
        /// <param name="actionName"> 取得するアクション名</param>
        /// <returns> 指定されたアクションが押された場合は true、そうでない場合は false を返します。</returns>
        public bool GetActionDown(string actionName);

        /// <summary>
        /// 指定されたアクションが離されたかどうかを取得します。
        /// </summary>
        /// <param name="actionName"> 取得するアクション名</param>
        /// <returns> 指定されたアクションが離された場合は true、そうでない場合は false を返します。</returns>
        public bool GetActionUp(string actionName);

        /// <summary>
        /// 指定されたアクションが押されているかどうかを取得します。
        /// </summary>
        /// <param name="actionName"> 取得するアクション名</param>
        /// <returns> 指定されたアクションが押されている場合は true、そうでない場合は false を返します。</returns>
        public bool GetAction(string actionName);

        /// <summary>
        /// 指定された軸の値を取得します。スムージングや補間が適用される場合があります。
        /// </summary>
        /// <param name="side"> 取得する軸</param>
        /// <returns> 指定された軸の値を返します。値は -1.0 から 1.0 の範囲で返されます。</returns>
        public Vector2 GetAxis(GamepadStick side);

        /// <summary>
        /// 指定された軸の値を取得します。生の値を返すため、スムージングや補間は行われません。
        /// </summary>
        /// <param name="side"> 取得する軸</param>
        /// <returns> 指定された軸の生の値を返します。値は -1.0 から 1.0 の範囲で返されます。</returns>
        public Vector2 GetAxisRaw(GamepadStick side);

        /// <summary>
        /// マウスの現在の位置を取得します。
        /// </summary>
        public Vector2 MousePosition { get; }

        /// <summary>
        /// マウスの前回フレームからの移動量を取得します。
        /// </summary>
        public Vector2 MouseDelta { get; }

        /// <summary>
        /// マウスカーソルのロック状態を設定するかどうかを指定します。trueの場合、アプリケーションがフォーカスを持つときにカーソルがロックされます。falseの場合、カーソルはロックされません。
        /// </summary>
        /// <param name="shouldLock"> trueの場合、カーソルをロックするように設定します。falseの場合、カーソルのロックを解除します。</param>
        public void SetShouldLockCursorOnFocus(bool shouldLock);

        /// <summary>
        /// マウスカーソルのロック状態を設定します。ロック状態を変更する場合、changeVisibilityパラメータに応じてカーソルの可視性も変更されます。
        /// </summary>
        /// <param name="locked"> trueの場合、カーソルをロックし、falseの場合はロックを解除します。</param>
        /// <param name="changeVisibility"> trueの場合、カーソルの可視性も変更します。falseの場合は可視性を変更しません。</param>
        public void SetCursorLockState(bool locked, bool changeVisibility = true);

        /// <summary>
        /// 現在のカーソルのロック状態を取得します。trueの場合、カーソルはロックされており、falseの場合はロックされていません。
        /// </summary>
        public bool IsCursorLocked { get; }

    }
}
