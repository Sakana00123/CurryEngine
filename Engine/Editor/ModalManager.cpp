#include "pch.h"
#include "ModalManager.h"


namespace CurryEngine::Editor
{
	void ModalManager::OpenModal(const ModalData& data)
	{
		m_modals.push_back({ data, false });
	}

	void ModalManager::DrawModals()
	{
		for (size_t i = 0; i < m_modals.size(); ++i)
		{
			auto& modal = m_modals[i];

#ifdef USE_IMGUI
			// モーダルがまだ開かれていない場合、ImGui::OpenPopupを呼び出してモーダルを開く
			if (!modal.isOpened)
			{
				ImGui::OpenPopup(modal.data.title.c_str());
				modal.isOpened = true;
			}
			if (ImGui::BeginPopupModal(modal.data.title.c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize))
			{
				bool keepOpen = modal.data.drawContent();
				if (!keepOpen)
				{
					// モーダルを閉じる
					ImGui::CloseCurrentPopup();
					// モーダルをリストから削除
					m_modals.erase(m_modals.begin() + i);
					--i; // インデックスを調整
					ImGui::EndPopup();
					continue; // 次のモーダルに進む
				}
				ImGui::EndPopup();
			}
#endif // USE_IMGUI
		}
	}
}
