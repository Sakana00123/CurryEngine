#pragma once
#include <string>
#include <vector>
#include <functional>

namespace CurryEngine::Editor
{
	/**
	 * @brief モーダルのデータ
	 */
	 struct ModalData
	 {
		 std::string title;
		 std::function<bool()> drawContent; // モーダルの内容を描画する関数
	 };

	 /**
	  * @brief モーダルの管理クラス
	  */
	 class ModalManager
	 {
	 private:
		 /**
		  * @brief モーダルの内部用情報
		  */
		 struct Modal
		 {
			 ModalData data;
			 bool isOpened = false; // モーダルが開かたかどうかのフラグ
		 };
		 std::vector<Modal> m_modals; // モーダルのリスト
	 public:
		 ModalManager() = default;
		 ~ModalManager() = default;

		 /**
		  * @brief モーダルマネージャーのインスタンスを取得します。
		  * @return モーダルマネージャーのインスタンス
		  */
		 static ModalManager& Instance()
		 {
			 static ModalManager instance;
			 return instance;
		 }

		 /**
		  * @brief すべてのモーダルを閉じます。
		  */
		 void ClearModals()
		 {
			 m_modals.clear();
		 }

		 /**
		  * @brief モーダルを開きます。モーダルデータのdrawContent関数内でfalseを返すとモーダルが閉じます。
		  * @param data モーダルのデータ
		  */
		 void OpenModal(const ModalData& data);

		 /**
		  * @brief モーダルを描画します。
		  */
		 void DrawModals();
	 };
}
