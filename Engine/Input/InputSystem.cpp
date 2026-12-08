#include "pch.h"
#include "InputSystem.h"
#include "Engine/Rendering/Pipeline/Graphics.h"
#include "Engine/Scenes/Scene.h"
#include "Engine/Scenes/SceneManager.h"
#include "Engine/Core/EnginePaths.h"
#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI


static float ApplyLinearDeadzone(float value, float maxValue, float deadZoneSize) {
	if (value < -deadZoneSize) value += deadZoneSize;
	else if (value > deadZoneSize) value -= deadZoneSize;
	else return 0;
	//０〜１にスケーリング
	float scaledValue = value / (maxValue - deadZoneSize);
	return std::max<float>(-1.f, std::min<float>(scaledValue, 1.f));
}
static void ApplyStickDeadzone(float x, float y, DeadZoneMode deadZoneMode,
	float maxValue, float deadZoneSize, _Out_ float& resultX, _Out_ float& resultY)
{
	switch (deadZoneMode)
	{
	case DeadZoneMode::IndependentAxes:
		resultX = ApplyLinearDeadzone(x, maxValue, deadZoneSize);
		resultY = ApplyLinearDeadzone(y, maxValue, deadZoneSize);
		break;
	case DeadZoneMode::Circular:
	{
		float dist = sqrtf(x * x + y * y);
		float wanted = ApplyLinearDeadzone(dist, maxValue, deadZoneSize);
		float scale = (wanted > 0.f) ? (wanted / dist) : 0.f;
		resultX = std::max<float>(-1.f, std::min<float>(x * scale, 1.f));
		resultY = std::max<float>(-1.f, std::min<float>(y * scale, 1.f));
		break;
	}
	default://Deadzone::None
		resultX = ApplyLinearDeadzone(x, maxValue, 0);
		resultY = ApplyLinearDeadzone(y, maxValue, 0);
		break;
	}
}

void InputKey::Update(float elapsedTime)
{
	oldPressTime = pressTime;
	pressTime = (static_cast<USHORT>(GetAsyncKeyState(vKey)) & 0x8000) ? pressTime + elapsedTime : 0.0f;
}

void GamePad::Update(float elapsedTime)
{
	oldPressTime = pressTime;
	XINPUT_STATE state = InputSystem::GetXInputState();
	switch (keyType)
	{
	case KeyType::Key:
		pressTime = (state.Gamepad.wButtons & vKey) ? pressTime + elapsedTime : 0.0f;
		break;
	case KeyType::LeftTrigger:
		pressTime = (state.Gamepad.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD) ? pressTime + elapsedTime : 0.0f;
		break;
	case KeyType::RightTrigger:
		pressTime = (state.Gamepad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD) ? pressTime + elapsedTime : 0.0f;
		break;
	}
}


// コンストラクタ
InputSystem::InputSystem()
{

}

//初期化
void InputSystem::Initialize()
{
	directionKeys[static_cast<size_t>(Side::Left)][static_cast<size_t>(Direction::Up)] = std::make_unique<Keybord>('W');
	directionKeys[static_cast<size_t>(Side::Left)][static_cast<size_t>(Direction::Left)] = std::make_unique<Keybord>('A');
	directionKeys[static_cast<size_t>(Side::Left)][static_cast<size_t>(Direction::Down)] = std::make_unique<Keybord>('S');
	directionKeys[static_cast<size_t>(Side::Left)][static_cast<size_t>(Direction::Right)] = std::make_unique<Keybord>('D');

	directionKeys[static_cast<size_t>(Side::Right)][static_cast<size_t>(Direction::Up)] = std::make_unique<Keybord>('I');
	directionKeys[static_cast<size_t>(Side::Right)][static_cast<size_t>(Direction::Left)] = std::make_unique<Keybord>('J');
	directionKeys[static_cast<size_t>(Side::Right)][static_cast<size_t>(Direction::Down)] = std::make_unique<Keybord>('K');
	directionKeys[static_cast<size_t>(Side::Right)][static_cast<size_t>(Direction::Right)] = std::make_unique<Keybord>('L');

#if 0
	navigationKeys[static_cast<size_t>(Direction::Up)].emplace_back(std::make_unique<Keybord>('W'));
	navigationKeys[static_cast<size_t>(Direction::Up)].emplace_back(std::make_unique<Keybord>(VK_UP));
	navigationKeys[static_cast<size_t>(Direction::Up)].emplace_back(std::make_unique<GamePad>(XINPUT_GAMEPAD_DPAD_UP));

	navigationKeys[static_cast<size_t>(Direction::Left)].emplace_back(std::make_unique<Keybord>('A'));
	navigationKeys[static_cast<size_t>(Direction::Left)].emplace_back(std::make_unique<Keybord>(VK_LEFT));
	navigationKeys[static_cast<size_t>(Direction::Left)].emplace_back(std::make_unique<GamePad>(XINPUT_GAMEPAD_DPAD_LEFT));

	navigationKeys[static_cast<size_t>(Direction::Down)].emplace_back(std::make_unique<Keybord>('S'));
	navigationKeys[static_cast<size_t>(Direction::Down)].emplace_back(std::make_unique<Keybord>(VK_DOWN));
	navigationKeys[static_cast<size_t>(Direction::Down)].emplace_back(std::make_unique<GamePad>(XINPUT_GAMEPAD_DPAD_DOWN));

	navigationKeys[static_cast<size_t>(Direction::Right)].emplace_back(std::make_unique<Keybord>('D'));
	navigationKeys[static_cast<size_t>(Direction::Right)].emplace_back(std::make_unique<Keybord>(VK_RIGHT));
	navigationKeys[static_cast<size_t>(Direction::Right)].emplace_back(std::make_unique<GamePad>(XINPUT_GAMEPAD_DPAD_RIGHT));
#endif // 0



	inputKeys.clear();

	// 全VKを事前登録
	auto registerVKey = [&](int vk) {
		if (!vKeyMap.contains(vk)) {
			auto key = std::make_unique<Keybord>(vk);
			vKeyMap[vk] = key.get();
			// アクションには紐付けず、専用リストで管理
			rawKeys.push_back(std::move(key));
		}
		};

	// アルファベット
	for (int vk = 'A'; vk <= 'Z'; ++vk) {
		registerVKey(vk);
	}
	// 数字
	for (int vk = '0'; vk <= '9'; ++vk) {
		registerVKey(vk);
	}
	// ファンクションキー
	for (int vk = VK_F1; vk <= VK_F12; ++vk) {
		registerVKey(vk);
	}
	// よく使うキー
	registerVKey(VK_SPACE);
	registerVKey(VK_RETURN);
	registerVKey(VK_ESCAPE);
	registerVKey(VK_BACK);
	registerVKey(VK_TAB);
	registerVKey(VK_SHIFT);
	registerVKey(VK_CONTROL);
	registerVKey(VK_MENU);       // Alt
	registerVKey(VK_LSHIFT);
	registerVKey(VK_RSHIFT);
	registerVKey(VK_LCONTROL);
	registerVKey(VK_RCONTROL);
	registerVKey(VK_LMENU);
	registerVKey(VK_RMENU);

	// 矢印キー
	registerVKey(VK_UP);
	registerVKey(VK_DOWN);
	registerVKey(VK_LEFT);
	registerVKey(VK_RIGHT);

	// その他
	registerVKey(VK_INSERT);
	registerVKey(VK_DELETE);
	registerVKey(VK_HOME);
	registerVKey(VK_END);
	registerVKey(VK_PRIOR);      // Page Up
	registerVKey(VK_NEXT);       // Page Down

	// マウスボタン
	registerVKey(VK_LBUTTON);
	registerVKey(VK_RBUTTON);
	registerVKey(VK_MBUTTON);

	// ゲームパッドボタン
	auto registerGamePadButton = [&](std::string actionName, int button, KeyType type = KeyType::Key) {
		RegisterActionKey(actionName, button, InputDevice::GamePad, type);
		};
	// ゲームパッドのボタン登録
	registerGamePadButton("GamePad_A", XINPUT_GAMEPAD_A);
	registerGamePadButton("GamePad_B", XINPUT_GAMEPAD_B);
	registerGamePadButton("GamePad_X", XINPUT_GAMEPAD_X);
	registerGamePadButton("GamePad_Y", XINPUT_GAMEPAD_Y);
	registerGamePadButton("GamePad_LB", XINPUT_GAMEPAD_LEFT_SHOULDER);
	registerGamePadButton("GamePad_RB", XINPUT_GAMEPAD_RIGHT_SHOULDER);
	registerGamePadButton("GamePad_DU", XINPUT_GAMEPAD_DPAD_UP);
	registerGamePadButton("GamePad_DD", XINPUT_GAMEPAD_DPAD_DOWN);
	registerGamePadButton("GamePad_DL", XINPUT_GAMEPAD_DPAD_LEFT);
	registerGamePadButton("GamePad_DR", XINPUT_GAMEPAD_DPAD_RIGHT);
	registerGamePadButton("GamePad_LS", XINPUT_GAMEPAD_LEFT_THUMB);
	registerGamePadButton("GamePad_RS", XINPUT_GAMEPAD_RIGHT_THUMB);
	// トリガー
	registerGamePadButton("GamePad_LT", 0, KeyType::LeftTrigger);
	registerGamePadButton("GamePad_RT", 0, KeyType::RightTrigger);
	// スタート/バックボタン
	registerGamePadButton("GamePad_START", XINPUT_GAMEPAD_START);
	registerGamePadButton("GamePad_BACK", XINPUT_GAMEPAD_BACK);

	//アクションとキーの登録
	inputKeys["attack"].emplace_back(std::make_unique<Mouse>(VK_RBUTTON));

	//inputKeys["test0"].emplace_back(std::make_unique<Mouse>(VK_LBUTTON));
	//inputKeys["test0"].emplace_back(std::make_unique<GamePad>(XINPUT_GAMEPAD_LEFT_SHOULDER));
	//inputKeys["test0"].emplace_back(std::make_unique<GamePad>(0, KeyType::LeftTrigger));

	//inputKeys["jump"].emplace_back(std::make_unique<Keybord>(VK_SPACE));

	inputKeys["ok"].emplace_back(std::make_unique<Mouse>(VK_LBUTTON));
	inputKeys["ok"].emplace_back(std::make_unique<Keybord>(VK_RETURN));

	inputKeys["Shift"].emplace_back(std::make_unique<Keybord>(VK_SHIFT));

	inputKeys["Alt"].emplace_back(std::make_unique<Keybord>(VK_MENU));
	inputKeys["Enter"].emplace_back(std::make_unique<Keybord>(VK_RETURN));
	inputKeys["Delete"].emplace_back(std::make_unique<Keybord>(VK_DELETE));

	inputKeys["Up"].emplace_back(std::make_unique<Keybord>(VK_UP));
	inputKeys["Up"].emplace_back(std::make_unique<Keybord>('W'));
	inputKeys["Left"].emplace_back(std::make_unique<Keybord>(VK_LEFT));
	inputKeys["Left"].emplace_back(std::make_unique<Keybord>('A'));
	inputKeys["Down"].emplace_back(std::make_unique<Keybord>(VK_DOWN));
	inputKeys["Down"].emplace_back(std::make_unique<Keybord>('S'));
	inputKeys["Right"].emplace_back(std::make_unique<Keybord>(VK_RIGHT));
	inputKeys["Right"].emplace_back(std::make_unique<Keybord>('D'));


	inputKeys["Space"].emplace_back(std::make_unique<Keybord>(VK_SPACE));


	inputKeys["Pause"].emplace_back(std::make_unique<Keybord>(VK_BACK));

	inputKeys["Backspace"].emplace_back(std::make_unique<Keybord>(VK_BACK));


	// ファイルに保存されているキー設定を読み込む
	LoadInputSettings();

	// RawInputの初期化
	RAWINPUTDEVICE rid{};
	rid.usUsagePage = 0x01; // HID_USAGE_PAGE_GENERIC
	rid.usUsage = 0x02;     // HID_USAGE_GENERIC_MOUSE
	rid.dwFlags = 0;
	rid.hwndTarget = Graphics::GetHwnd();
	RegisterRawInputDevices(&rid, 1, sizeof(rid));
}

//終了化
void InputSystem::Finalize()
{
	SaveInputSettings();
}

void InputSystem::ResetInputState()
{
	// 全キーの押下時間をリセット
	for (auto& [action, keys] : inputKeys)
	{
		for (auto& key : keys)
		{
			key->Update(0.f); // Updateで押下時間を更新するため、0秒経過として呼び出す
		}
	}
	for (auto& key : rawKeys)
	{
		key->Update(0.f);
	}
	for (auto& keys : directionKeys) {
		for (auto& key : keys) {
			key->Update(0.f);
		}
	}

	// マウスカーソルのロックを解除
	SetShouldLockCursorOnFocus(false);
	SetCursorLock(false);
}

void InputSystem::LoadInputSettings()
{
	// ファイルに保存されているキー設定を読み込む
	std::filesystem::path inputSettingsPath = std::filesystem::path(EnginePaths::InputSettingsFile);
	json inputSettingsJson;
	if (JsonFileHandler::LoadJsonFromFile(inputSettingsJson, inputSettingsPath.string(), JsonIOFormat::Auto))
	{
		if (inputSettingsJson.contains("ActionKeys") && inputSettingsJson["ActionKeys"].is_object())
		{
			// 保存された設定は、削除されたアクションやキー割り当てを含め、デフォルト設定を上書きします。
			inputKeys.clear();
			for (const auto& [action, keysJson] : inputSettingsJson["ActionKeys"].items())
			{
				if (keysJson.is_array())
				{
					inputKeys.try_emplace(action); // バインディングのないアクションを保持する。
					for (const auto& keyJson : keysJson)
					{
						int vKey = keyJson.value("vKey", 0);
						int deviceInt = keyJson.value("device", 0);
						int typeInt = keyJson.value("type", 0);
						InputDevice device = static_cast<InputDevice>(deviceInt);
						KeyType type = static_cast<KeyType>(typeInt);
						RegisterActionKey(action, vKey, device, type);
					}
				}
			}
			
		}
	}
}

void InputSystem::SaveInputSettings()
{
	// JSONにシリアライズ
	json inputSettingsJson;
	inputSettingsJson["ActionKeys"] = json::object();
	for (const auto& [action, keys] : inputKeys)
	{
		json keysJson = json::array();
		for (const auto& key : keys)
		{
			json keyJson;
			keyJson["vKey"] = key->GetVKey();
			keyJson["device"] = static_cast<int>(key->GetDeviceType());
			if (auto gamepadKey = dynamic_cast<GamePad*>(key.get()))
			{
				keyJson["type"] = static_cast<int>(gamepadKey->GetKeyType());
			}
			keysJson.push_back(keyJson);
		}
		inputSettingsJson["ActionKeys"][action] = keysJson;
	}
	// ファイルに保存
	std::filesystem::path inputSettingsPath = std::filesystem::path(EnginePaths::InputSettingsFile);
	JsonFileHandler::SaveJsonToFile(inputSettingsJson, inputSettingsPath.string(), JsonIOFormat::Auto);
}

// 更新処理
void InputSystem::Update(float elapsedTime)
{
	DWORD xinputResult = XInputGetState(static_cast<DWORD>(slot), &state);
	isGamePadConnected = (xinputResult == ERROR_SUCCESS);

	//入力情報の更新
	{
		if(isGamePadConnected)
		{
			//ゲームパッドのAxisLeft更新
			ApplyStickDeadzone(static_cast<float>(state.Gamepad.sThumbLX), static_cast<float>(state.Gamepad.sThumbLY),
				deadZoneMode, 32767.f, static_cast<float>(XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE),
				m_axis[static_cast<size_t>(Side::Left)][static_cast<size_t>(Axis::X)], m_axis[static_cast<size_t>(Side::Left)][static_cast<size_t>(Axis::Y)]);
			//ゲームパッドのAxisRight更新
			ApplyStickDeadzone(static_cast<float>(state.Gamepad.sThumbRX), static_cast<float>(state.Gamepad.sThumbRY),
				deadZoneMode, 32767.f, static_cast<float>(XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE),
				m_axis[static_cast<size_t>(Side::Right)][static_cast<size_t>(Axis::X)], m_axis[static_cast<size_t>(Side::Right)][static_cast<size_t>(Axis::Y)]);
		}
		else
		{
			//移動キー更新処理
			for (auto& keys : directionKeys) {
				for (auto& key : keys) {
					key->Update(elapsedTime);
				}
			}
			
			//値更新
#if 0
			ApplyStickDeadzone(
				static_cast<float>(directionKeys[static_cast<size_t>(Side::Left)][static_cast<size_t>(Direction::Right)]->IsPressed()) -
				static_cast<float>(directionKeys[static_cast<size_t>(Side::Left)][static_cast<size_t>(Direction::Left)]->IsPressed()),
				static_cast<float>(directionKeys[static_cast<size_t>(Side::Left)][static_cast<size_t>(Direction::Up)]->IsPressed()) -
				static_cast<float>(directionKeys[static_cast<size_t>(Side::Left)][static_cast<size_t>(Direction::Down)]->IsPressed()),
				deadZoneMode, 1.f, 0.f,
				m_axis[static_cast<size_t>(Side::Left)][static_cast<size_t>(Axis::X)], m_axis[static_cast<size_t>(Side::Left)][static_cast<size_t>(Axis::Y)]);
#else
			
			float right = 0.f;
			float left = 0.f;
			for (auto& key : inputKeys["Right"]) {
				if (key->IsPressed()) {
					right = 1.f;
					break;
				}
			}
			for (auto& key : inputKeys["Left"]) {
				if (key->IsPressed()) {
					left = 1.f;
					break;
				}
			}
			float up = 0.f;
			float down = 0.f;
			for (auto& key : inputKeys["Up"]) {
				if (key->IsPressed()) {
					up = 1.f;
					break;
				}
			}
			for (auto& key : inputKeys["Down"]) {
				if (key->IsPressed()) {
					down = 1.f;
					break;
				}
			}
			ApplyStickDeadzone(
				right - left,
				up - down,
				deadZoneMode, 1.f, 0.f,
				m_axis[static_cast<size_t>(Side::Left)][static_cast<size_t>(Axis::X)], m_axis[static_cast<size_t>(Side::Left)][static_cast<size_t>(Axis::Y)]);
#endif // 0


			ApplyStickDeadzone(
				static_cast<float>(directionKeys[static_cast<size_t>(Side::Right)][static_cast<size_t>(Direction::Right)]->IsPressed()) -
				static_cast<float>(directionKeys[static_cast<size_t>(Side::Right)][static_cast<size_t>(Direction::Left)]->IsPressed()),
				static_cast<float>(directionKeys[static_cast<size_t>(Side::Right)][static_cast<size_t>(Direction::Up)]->IsPressed()) -
				static_cast<float>(directionKeys[static_cast<size_t>(Side::Right)][static_cast<size_t>(Direction::Down)]->IsPressed()),
				deadZoneMode, 1.f, 0.f,
				m_axis[static_cast<size_t>(Side::Right)][static_cast<size_t>(Axis::X)], m_axis[static_cast<size_t>(Side::Right)][static_cast<size_t>(Axis::Y)]);
		}
		//ボタンの入力更新処理
		for (auto& actionKeys : inputKeys) {
			for (auto& key : actionKeys.second)	{
				key->Update(elapsedTime);
			}
		}
		// 全キーの更新処理
		for (auto& key : rawKeys) {
			key->Update(elapsedTime);
		}
	}

	// カーソルのロック状態を更新
	UpdateCursorClip();

	// カーソル位置の取得
	POINT cursor;
	::GetCursorPos(&cursor);
	ScreenToClient(Graphics::GetHwnd(), &cursor);

	// マウス座標更新
	mousePositionX[1] = mousePositionX[0];
	mousePositionY[1] = mousePositionY[0];
#ifdef USE_IMGUI
//#if 0

	// ImGuiの座標系に変換して座標を更新
	float x, y;
	Graphics::GetScreenSize(x, y);
	float left, top, right, bottom;
	Graphics::GetScreenRect(left, top, right, bottom);
	mousePositionX[0] = static_cast<int>(static_cast<float>(cursor.x - left) / (right - left) * x);
	mousePositionY[0] = static_cast<int>(static_cast<float>(cursor.y - top) / (bottom - top) * y);
#else
	// 1920x1080に収まるようにスケーリングして座標を更新
	float screenWidth, screenHeight;
	Graphics::GetScreenSize(screenWidth, screenHeight);
	mousePositionX[0] = static_cast<int>(static_cast<float>(cursor.x) / screenWidth * 1920.f);
	mousePositionY[0] = static_cast<int>(static_cast<float>(cursor.y) / screenHeight * 1080.f);
#endif // USE_IMGUI

	//アクティブデバイス判定

	//コントローラー
	{
		auto buttons = state.Gamepad.wButtons;
		auto lx = state.Gamepad.sThumbLX;
		auto ly = state.Gamepad.sThumbLY;
		// ボタンが押された or スティックが動いたらアクティブデバイスを切り替え
		if (buttons != 0 || abs(lx) > XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE || abs(ly) > XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE) {
			activeDevice = InputDevice::GamePad;
		}
	}
	//キーボード
	{
		for (int vk = 0x08; vk <= 0xFE; ++vk) {
			if (GetAsyncKeyState(vk) & 0x8000) {
				activeDevice = InputDevice::Keybord;
			}
		}
	}
	//マウス
	{
		if (GetAsyncKeyState(VK_LBUTTON) & 0x8000 ||
			GetAsyncKeyState(VK_RBUTTON) & 0x8000 ||
			mousePositionX[0] != mousePositionX[1] ||
			mousePositionY[0] != mousePositionY[1]) {
			activeDevice = InputDevice::Mouse;
		}
	}
}

void InputSystem::EndFrame()
{
	//入力情報クリア
	inputChar = {};
	inputKeyDown = {};
	inputString.clear();
	keyString.clear();
	wheelDelta = 0.f;
	rawDeltaX = rawDeltaY = 0;
}

LRESULT InputSystem::HandleMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg)
	{
	case WM_CHAR:
	{
		inputChar = wParam;
		inputString += static_cast<wchar_t>(wParam);
		break;
	}
	case WM_KEYDOWN:
	{
		inputKeyDown = wParam;
		keyString += static_cast<char>(wParam);
		break;
	}
	case WM_MOUSEWHEEL:
	{
		wheelDelta += static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / static_cast<float>(WHEEL_DELTA);
		break;
	}
	case WM_INPUT:
	{
		if (!cursolLock) break;            // ロック外は無視
		RAWINPUT raw{};
		UINT size = sizeof(raw);
		if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT,
			&raw, &size, sizeof(RAWINPUTHEADER)) == static_cast<UINT>(-1)) break;
		if (raw.header.dwType != RIM_TYPEMOUSE) break;
		if (raw.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) break; // 絶対座標は今回は取らない
		rawDeltaX += raw.data.mouse.lLastX;
		rawDeltaY += raw.data.mouse.lLastY;
		break;
	}
	default:
		break;
	}
	return 0;
}

bool InputSystem::GetInputState(const std::string& action, InputStateMask state, DeviceFlags flag)
{
	// 入力無効時は常に false
	if (!inputEnabled) return false;

	auto it = inputKeys.find(action);
	if (it != inputKeys.end())
	{
		const auto& keys = it->second;
		for (auto& key : keys) {
			switch (flag)
			{
			case DeviceFlags::KeyboardOnly:
				if (key->GetDeviceType() != InputDevice::Keybord) continue;
				break;
			case DeviceFlags::MouseOnly:
				if (key->GetDeviceType() != InputDevice::Mouse) continue;
				break;
			case DeviceFlags::GamePadOnly:
				if (key->GetDeviceType() != InputDevice::GamePad) continue;
				break;
			case DeviceFlags::KeyboardAndMouse:
				if (key->GetDeviceType() == InputDevice::GamePad) continue;
				break;
			case DeviceFlags::KeyboardAndGamePad:
				if (key->GetDeviceType() == InputDevice::Mouse) continue;
				break;
			case DeviceFlags::MouseAndGamePad:
				if (key->GetDeviceType() == InputDevice::Keybord) continue;
				break;
			}
			switch (state)
			{
			case InputStateMask::Trigger:
				if (key->IsTrigger()) return true;
				break;
			case InputStateMask::Release:
				if (key->IsRelease()) return true;
				break;
			default:
				if (key->IsPressed()) return true;
				break;
			}
		}
	}
	return false;
}

void InputSystem::RegisterKey(const std::string& action, std::unique_ptr<InputKey> key)
{
	int vKey = key->GetVKey();
	if (vKey == 0) {
		LOG_ERROR(std::format("Invalid vKey for action '{}'", action));
		return;
	}
	// 既に同じ vKey のキーが登録されていないかチェック
	if (!vKeyMap.contains(vKey)) {
		vKeyMap[vKey] = key.get(); // vKey と InputKey* をマッピングに登録
		std::unique_ptr<InputKey> keyCopy = std::make_unique<InputKey>(*key); // InputKey のコピーを作成
		rawKeys.push_back(std::move(keyCopy)); // 登録されたキーを rawKeys に保持
	}
	inputKeys[action].emplace_back(std::move(key));
}

void InputSystem::RegisterActionKey(const std::string& action, int vKey, InputDevice device, KeyType type)
{
	std::unique_ptr<InputKey> key;
	switch (device)
	{
	case InputDevice::Keybord:
		key = std::make_unique<Keybord>(vKey);
		break;
	case InputDevice::Mouse:
		key = std::make_unique<Mouse>(vKey);
		break;
	case InputDevice::GamePad:
		key = std::make_unique<GamePad>(vKey, type);
		break;
	default:
		return; // 無効なデバイス種別は登録しない
	}
	if (!key)
	{
		LOG_ERROR(std::format("Failed to create InputKey for action '{}', vKey: {}, device: {}", action, vKey, static_cast<int>(device)));
		return;
	}
	bool alreadyRegistered = false;
	// 既に同じ vKey のキーが登録されていないかチェック
	for (const auto& existingKey : inputKeys[action]) {
		if (existingKey->GetVKey() == vKey && existingKey->GetDeviceType() == device) {
			if (const auto* gamepad = dynamic_cast<const GamePad*>(existingKey.get());
				gamepad && gamepad->GetKeyType() != type)
				continue;
			alreadyRegistered = true;
			break;
		}
	}
	if (!alreadyRegistered)
	{
		inputKeys[action].emplace_back(std::move(key));
	}
}

bool InputSystem::GetKeyTrigger(int vKey)
{
	auto it = vKeyMap.find(vKey);
	return (it != vKeyMap.end()) ? it->second->IsTrigger() : false;
}

bool InputSystem::GetKeyRelease(int vKey)
{
	auto it = vKeyMap.find(vKey);
	return (it != vKeyMap.end()) ? it->second->IsRelease() : false;
}

float InputSystem::GetAxis(Side side, Axis axis)
{
	return m_axis[static_cast<size_t>(side)][static_cast<size_t>(axis)];
}

int InputSystem::GetAxisRaw(Side side, Axis axis)
{
	return static_cast<int>(round(GetAxis(side, axis)));
}

Direction InputSystem::GetAxisDirection()
{
	int ax = GetAxisRaw(Side::Left, Axis::X);
	int ay = GetAxisRaw(Side::Left, Axis::Y);
	if (ax == 1) return Direction::Right;
	if (ax == -1) return Direction::Left;
	if (ay == 1) return Direction::Up;
	if (ay == -1) return Direction::Down;
	return Direction::None;
}

void InputSystem::GetMouseDelta(int& x, int& y)
{
	if (cursolLock)
	{
		x = rawDeltaX;
		y = rawDeltaY;
	}
	else
	{
		x = mousePositionX[0] - mousePositionX[1];
		y = mousePositionY[0] - mousePositionY[1];
	}
}

int InputSystem::GetMousePositionX()
{
	return mousePositionX[0];
}

int InputSystem::GetMousePositionY()
{
	return mousePositionY[0];
}

void InputSystem::GetMousePosition(float position[2])
{
	position[0] = static_cast<float>(mousePositionX[0]);
	position[1] = static_cast<float>(mousePositionY[0]);
}

Vector2 InputSystem::GetMousePosition()
{
	return Vector2(static_cast<float>(mousePositionX[0]), static_cast<float>(mousePositionY[0]));
}

int InputSystem::GetOldMousePositionX()
{
	return mousePositionX[1];
}

int InputSystem::GetOldMousePositionY()
{
	return mousePositionY[1];
}

float InputSystem::GetWheelDelta()
{
	return wheelDelta;
}

void InputSystem::OnFocus(bool focused)
{
	if (!focused)
	{
		// フォーカスを失った場合、カーソルのロックを解除
		SetCursorLock(false);
	}
	else
	{
		// フォーカスを得た場合、カーソルのロック状態を復元
		if (shouldLockCursorOnFocus)
			SetCursorLock(true);
	}
}

void InputSystem::SetCursorLock(bool lock, bool changeVisible)
{
	cursolLock = lock;
	rawDeltaX = rawDeltaY = 0;
	UpdateCursorClip();                 // lock=trueで適用、falseで解除
	if (changeVisible)
		SetCursorVisible(!lock);
}

bool InputSystem::IsCursorLock()
{
	return cursolLock;
}

bool InputSystem::IsCursorVisible()
{
	return cursolVisible;
}

void InputSystem::UpdateCursorClip()
{
	HWND hwnd = Graphics::GetHwnd();
	if (!cursolLock || GetForegroundWindow() != hwnd)
	{
		ReleaseCursorClip();
		return;
	}

	POINT c;
#ifdef USE_IMGUI
	float l, t, r, b;
	Graphics::GetScreenRect(l, t, r, b);   // Updateの変換式から、クライアント座標と判断
	c.x = static_cast<LONG>((l + r) * 0.5f);
	c.y = static_cast<LONG>((t + b) * 0.5f);
#else
	RECT rc; GetClientRect(hwnd, &rc);
	c.x = (rc.left + rc.right) / 2;
	c.y = (rc.top + rc.bottom) / 2;
#endif
	ClientToScreen(hwnd, &c);

	RECT clip{ c.x, c.y, c.x + 1, c.y + 1 };
	if (!clipped || !EqualRect(&clip, &clipRect))
	{
		ClipCursor(&clip);
		clipRect = clip;
		clipped = true;
	}
}

void InputSystem::ReleaseCursorClip()
{
	if (clipped)
	{
		ClipCursor(nullptr);
		clipped = false;
	}
}
