#include "igui.h"

#include <utility>

IGui::IGui(std::string tabName)
	: tabName_(std::move(tabName))
{
}
