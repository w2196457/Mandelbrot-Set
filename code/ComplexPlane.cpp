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
							int count = countIterations(coord);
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
		<< "Left-Click to Zoom In" << "\n"
		<< "Right-Click to Zoom Out" << "\n"
		<< "Zoom Level: " << m_zoomCount;
	text.setString(oss.str());
}


size_t ComplexPlane::countIterations(Vector2f coord)
{
	complex<float> z(coord.x, coord.y);
	//mandelbrot
	complex<float> c = z;
	
	//julia1
	//complex<float> c(-0.8f, 0.156f);
	//julia2
	//complex<float> c(-0.4f, -0.59f);
	
	size_t i = 0;
	while((z.real() * z.real() + z.imag() * z.imag()) < 4.0f && i < MAX_ITER)
	{
		z = pow(z, m_exponent) + c;
		i++;
	}
	return i;
}

void ComplexPlane::iterationsToRGB(size_t count, Uint8& r, Uint8& g, Uint8& b)
{
	float t = (float)count / (float)MAX_ITER;
	r = (Uint8)(9 * (1 - t) * t * t * t * 255);
	g = (Uint8)(15 * (1 - t) * (1 - t) * t * t * 255);
	b = (Uint8)(8.5 * (1 - t) * (1 - t) * (1 - t) * t * 255);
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