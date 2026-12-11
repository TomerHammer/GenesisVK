#pragma once

#include <string>

class IGui
{
public:
	explicit IGui(std::string tabName);
	virtual ~IGui() = default;

	IGui(IGui const&) = delete;
	IGui& operator=(IGui const&) = delete;
	IGui(IGui&&) = delete;
	IGui& operator=(IGui&&) = delete;

	[[nodiscard]] std::string const& tab_name() const { return tabName_; }
	virtual void draw_controls() = 0;

private:
	std::string tabName_;
};
