#pragma once

#include <vector>

class Camera;
class IGui;

class Menu
{
public:
	Menu() = default;
	Menu(Menu const&) = delete;
	Menu& operator=(Menu const&) = delete;

	void toggle() { open_ = !open_; }
	void draw(Camera const& camera);
	void add_gui(IGui& gui);

private:
	// Application owns registered objects for the duration of the render loop.
	std::vector<IGui*> guis_;
	bool open_ = false;
};
