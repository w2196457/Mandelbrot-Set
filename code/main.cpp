#include <iostream>
#include "ComplexPlane.h"

int main()
{
	int windowWidth = VideoMode::getDesktopMode().width / 2;
	int windowHeight = VideoMode::getDesktopMode().height / 2;
	RenderWindow window(VideoMode(windowWidth, windowHeight), "Mandelbrot Set", Style::Default);
	ComplexPlane plane(windowWidth, windowHeight);

	Font font;
	if (!font.loadFromFile("fonts/Manrope-Regular.ttf"))
	{
		cerr << "Error loading font file." << endl;
		return -1;
	}

	Text text;
	text.setFont(font);
	text.setFillColor(Color::White);
	text.setCharacterSize(12);
	while (window.isOpen())
	{
		// Input segment
		Event event;
		while (window.pollEvent(event))
		{
			if (event.type == Event::Closed)
				window.close();

			if (event.type == Event::MouseButtonPressed)
			{
				if (event.mouseButton.button == Mouse::Left)
				{
					plane.setCenter(Vector2i(event.mouseButton.x, event.mouseButton.y));
					plane.zoomIn();
				}
				else if (event.mouseButton.button == Mouse::Right)
				{
					plane.setCenter(Vector2i(event.mouseButton.x, event.mouseButton.y));
					plane.zoomOut();
				}
			}

			if (event.type == Event::MouseMoved)
				plane.setMouseLocation(Vector2i(event.mouseMove.x, event.mouseMove.y));

			if (event.type == Event::KeyPressed)
			{
				switch (event.key.code)
				{
					case Keyboard::Escape:
						window.close();
						break;
					case Keyboard::P:
						plane.cyclePalette();
						break;
					case Keyboard::C:
						plane.cycleSet();
						break;
					case Keyboard::Up:
						plane.expMod(true);
						break;
					case Keyboard::Down:
						plane.expMod(false);
						break;
					default:
						break;
				}
			}

		}

		// Scene update segment
		plane.updateRender();
		plane.loadText(text);

		// Draw scene segment
		window.clear();
		window.draw(plane);
		window.draw(text);
		window.display();
	}
}