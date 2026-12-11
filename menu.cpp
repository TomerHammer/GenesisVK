#include "menu.h"

#include <imgui.h>

#include "camera.h"
#include "igui.h"

void Menu::add_gui(IGui& gui)
{
	guis_.push_back(&gui);
}

void Menu::draw(Camera const& camera)
{
	if (!open_)
	{
		return;
	}

	ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
	ImGui::SetNextWindowSize(ImVec2(680.0f, 320.0f), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("GenesisVK", &open_, ImGuiWindowFlags_NoMove))
	{
		const auto& position = camera.position();
		ImGui::Text("Camera  X %.2f  Y %.2f  Z %.2f", position.x, position.y, position.z);
		if (ImGui::BeginTabBar("ModuleTabs"))
		{
			for (auto* gui : guis_)
			{
				ImGui::PushID(gui);
				if (ImGui::BeginTabItem(gui->tab_name().c_str()))
				{
					gui->draw_controls();
					ImGui::EndTabItem();
				}
				ImGui::PopID();
			}
			ImGui::EndTabBar();
		}
	}
	ImGui::End();
}
