#include "ComplexPlane.h"

ComplexPlane::ComplexPlane(int pixelWidth, int pixelHeight) : m_vArray(PrimitiveType::Points, pixelWidth* pixelHeight)
{
	m_pixel_size = Vector2i(pixelWidth, pixelHeight);
	m_aspect_ratio = (float)pixelHeight / (float)pixelWidth;
	m_plane_center = Vector2f(0.0f, 0.0f);
	m_plane_size = Vector2f(BASE_WIDTH, BASE_HEIGHT * m_aspect_ratio);
	m_zoomCount = 0;
	m_state = State::CALCULATING;
	m_exponent = 2.0f;
	m_fractalSet = FractalSet::MANDELBROT;
	m_palette = ColorPalette::ORIGINAL;
}

void ComplexPlane::draw(RenderTarget& target, RenderStates states) const
{
	target.draw(m_vArray);
}

void ComplexPlane::updateRender()
{
	
	if (m_state == State::CALCULATING)
	{
		vector<thread> threadPool;
		// Divide screen
		int chunkSize = m_pixel_size.y / 4;
		for (int t = 0; t < 4; t++)
		{
			// Find starting and ending rows for current thread
			int startingRow = t * chunkSize;
			int endingRow = startingRow + chunkSize;
			// Push back new thread object
			threadPool.push_back(thread([this, startingRow, endingRow]() // Pass lambda function for first thread argument
				{
					for (int i = startingRow; i < endingRow && i < m_pixel_size.y; ++i)
					{
						for (int j = 0; j < m_pixel_size.x; ++j)
						{
							m_vArray[j + i * m_pixel_size.x].position = { (float)j, (float)i };
							Vector2f coord = mapPixelToCoords(Vector2i(j, i));
							size_t count = countIterations(coord);
							Uint8 r, g, b;
							iterationsToRGB(count, r, g, b);

							m_vArray[j + i * m_pixel_size.x].color = { r, g, b };
						}
					}
				}));	
		}
		// Wait for all threads to finish
		for (int t = 0; t < threadPool.size(); t++)
		{
			threadPool.at(t).join();
		}
		m_state = State::DISPLAYING;
	}
}

void ComplexPlane::zoomIn()
{
	m_zoomCount++;
	float xNew = float(BASE_WIDTH * pow(BASE_ZOOM, m_zoomCount));
	float yNew = float(BASE_HEIGHT * pow(BASE_ZOOM, m_zoomCount) * m_aspect_ratio);
	m_plane_size = Vector2f(xNew, yNew);
	m_state = State::CALCULATING;
}

void ComplexPlane::zoomOut()
{
	m_zoomCount--;
	float xNew = float(BASE_WIDTH * pow(BASE_ZOOM, m_zoomCount));
	float yNew = float(BASE_HEIGHT * pow(BASE_ZOOM, m_zoomCount) * m_aspect_ratio);
	m_plane_size = Vector2f(xNew, yNew);
	m_state = State::CALCULATING;
}

void ComplexPlane::setCenter(Vector2i mousePixel)
{
	m_plane_center = mapPixelToCoords(mousePixel);
	m_state = State::CALCULATING;
}

void ComplexPlane::setMouseLocation(Vector2i mousePixel)
{
	m_mouseLocation = mapPixelToCoords(mousePixel);
}

void ComplexPlane::loadText(Text& text)
{
	ostringstream oss;
	oss << fractalSetToString() << "\n"
		<< "Center: (" << m_plane_center.x << ", " << m_plane_center.y << ")\n"
		<< "Cursor: (" << m_mouseLocation.x << ", " << m_mouseLocation.y << ")\n"
		<< "Left-click to Zoom In" << "\n"
		<< "Right-click to Zoom Out" << "\n"
		<< "Zoom Level: " << m_zoomCount << "\n"
		<< "Press P to change Palette" << "\n"
		<< "Press C to change Fractal Set" << "\n"
		<< "Press Up or Down to change exponent value";
	text.setString(oss.str());
}

void ComplexPlane::expMod(bool up)
{
	if (up)
	{
		m_exponent += 1.0f;
		m_state = State::CALCULATING;
	}
	else if (m_exponent > 2.0f)
	{
		m_exponent -= 1.0f;
		m_state = State::CALCULATING;
	}
}

void ComplexPlane::cycleSet()
{
	switch (m_fractalSet)
	{
	case FractalSet::MANDELBROT:
		m_fractalSet = FractalSet::JULIA;
		break;
	case FractalSet::JULIA:
		m_fractalSet = FractalSet::BURNING_SHIP;
		break;
	case FractalSet::BURNING_SHIP:
		m_fractalSet = FractalSet::MANDELBROT;
		break;
	}
	m_state = State::CALCULATING;
}

size_t ComplexPlane::countIterations(Vector2f coord)
{
	//julia1
	//complex<float> c(-0.8f, 0.156f);
	////julia2
	//complex<float> c(-0.4f, -0.59f);

	complex<float> z, c;

	switch (m_fractalSet)
	{
		case FractalSet::MANDELBROT:
			z = complex<float>(coord.x, coord.y);
			c = z;
			break;
		case FractalSet::JULIA:
			// Initialize c for Julia set
			z = complex<float>(coord.x, coord.y);
			c = complex<float>(-0.8f, 0.156f);
			break;
		case FractalSet::BURNING_SHIP:
			// Initialize z for Burning Ship set
			z = complex<float>(0.0f, 0.0f);
			c = complex<float>(coord.x, coord.y);
			break;
	}
	
	size_t i = 0;
	while((z.real() * z.real() + z.imag() * z.imag()) < 4.0f && i < MAX_ITER)
	{
		if (m_fractalSet == FractalSet::BURNING_SHIP) 
		{
			z = complex<float>(abs(z.real()), abs(z.imag()));
		}

		z = pow(z, m_exponent) + c;
		i++;
	}
	return i;
}


void ComplexPlane::cyclePalette() 
{
	switch (m_palette) 
	{
	case ColorPalette::ORIGINAL:
		m_palette = ColorPalette::NIGHTCITY;
		break;

	case ColorPalette::NIGHTCITY:
		m_palette = ColorPalette::FIRE;
		break;
	
	case ColorPalette::FIRE:
		m_palette = ColorPalette::ORIGINAL;
		break;
	}

	m_state = State::CALCULATING;

}

void ComplexPlane::iterationsToRGB(size_t count, Uint8& r, Uint8& g, Uint8& b)
{
	float t = (float)count / (float)MAX_ITER;

	if (count == MAX_ITER)
	{
		r = 0;
		g = 0;
		b = 0;
		return;
	}

	switch (m_palette)
	{
	case ColorPalette::ORIGINAL:
		r = (Uint8)(9 * (1 - t) * t * t * t * 255);
		g = (Uint8)(15 * (1 - t) * (1 - t) * t * t * 255);
		b = (Uint8)(8.5 * (1 - t) * (1 - t) * (1 - t) * t * 255);
		break;

	case ColorPalette::NIGHTCITY:
		r = (Uint8)(255 * pow(sin(3.56960f * t), 2));
		g = (Uint8)(255 * t * t);
		b = (Uint8)(255 * sin(3.14159f * t / 1.75));
		break;

	case ColorPalette::FIRE:
		r = (Uint8)(9 * (1 - t) * t * 255 / 2.25);
		g = (Uint8)(9 * (1 - t) * t * t * t * 255);
		b = (Uint8)(1.5 * (1 - t) * t * t * t * 255);
		break;
	}
	
}

Vector2f ComplexPlane::mapPixelToCoords(Vector2i mousePixel)
{
	float x = (float)mousePixel.x / (float)m_pixel_size.x;
	float y = (float)mousePixel.y / (float)m_pixel_size.y;
	x = m_plane_center.x + x * m_plane_size.x - m_plane_size.x / 2.0f;
	y = m_plane_center.y + y * m_plane_size.y - m_plane_size.y / 2.0f;
	return Vector2f(x, y);
}

string ComplexPlane::fractalSetToString()
{
	switch(m_fractalSet)
	{
		case FractalSet::MANDELBROT:
			return "Mandelbrot Set";
		case FractalSet::JULIA:
			return "Julia Set";
		case FractalSet::BURNING_SHIP:
			return "Burning Ship Set";
		default:
			return "Unknown set";
	}
}