#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <fstream>
#include <iostream>
#include <string>
#include <sstream>

class ImageHandler
{
private:
#define r(field) read((char*)&(field), sizeof(field))
#define w(field) write((char*)&(field), sizeof(field))

	struct BITMAPINFOHEADER
	{
		glm::i32 size;					// the size of this header
		glm::i32 width;					// bitmap width in pixels
		glm::i32 height;				// bitmap height in pixels
		glm::i16 colorPlanes;			// number of color planes
		glm::i16 bitsPerPixel;			// number of bits per pixel
		glm::i32 compression;			// compression method being used; 0 means no compression
		glm::i32 imageSize;				// image size; a dummy 0 can be given for BI_RGB (no compression) bitmaps
		glm::i32 intendedResolutionX;	// intended horizontal resolution; 0 means unspecified
		glm::i32 intendedResolutionY;	// intended vertical resolution; 0 means unspecified
		glm::i32 colorTableSize;		// number of color table entries used by the bitmap; 0 means default
		glm::i32 importantColors;		// number of color table entries considered important for display, or 0 if all are

		BITMAPINFOHEADER(const size_t sideLength)
		{
			this->size = static_cast<glm::i32>(sizeof(BITMAPINFOHEADER));
			this->width = static_cast<glm::i32>(sideLength);
			this->height = -static_cast<glm::i32>(sideLength);
			this->colorPlanes = 1;
			this->bitsPerPixel = 32;
			this->compression = 0;
			this->imageSize = static_cast<glm::i32>(sideLength * sideLength * (bitsPerPixel / 8));
			this->intendedResolutionX = 0;
			this->intendedResolutionY = 0;
			this->colorTableSize = 0;
			this->importantColors = 0;
		}

		static BITMAPINFOHEADER Read(std::ifstream& file)
		{
			BITMAPINFOHEADER header(0);

			file
				.r(header.size)
				.r(header.width)
				.r(header.height)
				.r(header.colorPlanes)
				.r(header.bitsPerPixel)
				.r(header.compression)
				.r(header.imageSize)
				.r(header.intendedResolutionX)
				.r(header.intendedResolutionY)
				.r(header.colorTableSize)
				.r(header.importantColors);

			BITMAPINFOHEADER test(0);

			if (header.size != test.size ||
				header.width <= test.width ||
				header.height == test.height ||
				header.colorPlanes != test.colorPlanes ||
				header.bitsPerPixel != test.bitsPerPixel ||
				header.compression != test.compression ||
				header.imageSize < test.imageSize ||
				header.intendedResolutionX < test.intendedResolutionX ||
				header.intendedResolutionY < test.intendedResolutionY ||
				header.colorTableSize != test.colorTableSize ||
				header.importantColors != test.importantColors)
			{
				std::cerr << "The file is corrupted!" << std::endl;
				exit(1);
			}

			return header;
		}

		static void Write(std::ofstream& file, const BITMAPINFOHEADER& header)
		{
			file
				.w(header.size)
				.w(header.width)
				.w(header.height)
				.w(header.colorPlanes)
				.w(header.bitsPerPixel)
				.w(header.compression)
				.w(header.imageSize)
				.w(header.intendedResolutionX)
				.w(header.intendedResolutionY)
				.w(header.colorTableSize)
				.w(header.importantColors);
		}
	};

	struct BITMAPFILEHEADER
	{
		glm::i32 size;	// 'BM' ASCII code
		glm::i32 zero;	// size of the whole file in bytes
		glm::i32 start;	// zero
		glm::i16 BM;	// the address start byte of the data

		BITMAPFILEHEADER(const size_t dataSize, const size_t headerSize)
		{
			this->BM = static_cast<glm::i16>(0x4D42);
			this->zero = 0;
			this->start = static_cast<glm::i32>(sizeof(BM) + sizeof(size) + sizeof(zero) + sizeof(start) + headerSize);
			this->size = static_cast<glm::i32>(dataSize * 2 + start);
		}

		static BITMAPFILEHEADER Read(std::ifstream& file)
		{
			BITMAPFILEHEADER header(0, 0);

			file
				.r(header.BM)
				.r(header.size)
				.r(header.zero)
				.r(header.start);

			BITMAPFILEHEADER test(0, 0);

			if (header.BM != test.BM || header.zero != test.zero || header.start < test.start || header.size <= test.size)
			{
				std::cerr << "The file is corrupted!" << std::endl;
				exit(1);
			}

			return header;
		}

		static void Write(std::ofstream& file, const BITMAPFILEHEADER& header)
		{
			file
				.w(header.BM)
				.w(header.size)
				.w(header.zero)
				.w(header.start);
		}
	};

	static std::shared_ptr<std::vector<std::shared_ptr<glm::vec3>>> Read(std::ifstream& file, const BITMAPINFOHEADER bmpIH)
	{
		const size_t length = static_cast<size_t>(bmpIH.width * std::abs(bmpIH.height));

		const std::shared_ptr<std::vector<std::shared_ptr<glm::vec3>>> result = std::make_shared<std::vector<std::shared_ptr<glm::vec3>>>(length);
		std::vector<std::shared_ptr<glm::vec3>>* data = result.get();
		glm::u8 red = 0, green = 0, blue = 0, alpha = 0;
		glm::vec3 rgb{};

		for (size_t i = 0; i < length; ++i)
		{
			file
				.r(blue)
				.r(green)
				.r(red)
				.r(alpha);

			rgb = glm::vec3(red, green, blue) / 255.f;
			(*data)[i] = std::make_shared<glm::vec3>(rgb);
		}

		return result;
	}

	static void Write(std::ofstream& file, const std::vector<std::shared_ptr<glm::vec3>>& data)
	{
		glm::vec3 rgb{};
		glm::u8 red = 0, green = 0, blue = 0;
		glm::u8 alpha = static_cast<glm::i8>(0xFF);

		for (std::shared_ptr<glm::vec3> colorPtr : data)
		{
			rgb = *colorPtr.get() * 255.f;

			red = static_cast<glm::i8>(rgb.r);
			green = static_cast<glm::i8>(rgb.g);
			blue = static_cast<glm::i8>(rgb.b);

			file
				.w(blue)
				.w(green)
				.w(red)
				.w(alpha);
		}
	}

public:
	static std::shared_ptr<std::vector<std::shared_ptr<glm::vec3>>> LoadBMP(const char* fileName)
	{
		std::ifstream file(fileName, std::ios_base::binary);

		if (!file.is_open())
		{
			std::cerr << "Error opening the file! (" << fileName << ")" << std::endl;
			exit(1);
		}

		BITMAPFILEHEADER bmpFH = BITMAPFILEHEADER::Read(file);
		BITMAPINFOHEADER bmpIH = BITMAPINFOHEADER::Read(file);

		const std::shared_ptr<std::vector<std::shared_ptr<glm::vec3>>> result = Read(file, bmpIH);

		std::string line;
		file >> line;

		if (!line.empty())
		{
			std::cerr << "Something went wrong while reading the file! (" << fileName << ")" << std::endl;
			exit(1);
		}

		file.close();

		return result;
	}

	static void SaveBMP(const char* fileName, const std::vector<std::shared_ptr<glm::vec3>>& data)
	{
		size_t dataSize = data.size();
		size_t sideLength = static_cast<size_t>(sqrt(dataSize));

		if (sideLength * sideLength != dataSize)
		{
			std::cerr << "The data is corrupted!" << std::endl;
			exit(1);
		}

		std::ofstream file(fileName, std::ios_base::binary);

		if (!file.is_open())
		{
			std::cerr << "Error opening the file! (" << fileName << ")" << std::endl;
			exit(1);
		}

		BITMAPINFOHEADER bmpIH(sideLength);
		BITMAPFILEHEADER bmpFH(dataSize, bmpIH.size);

		BITMAPFILEHEADER::Write(file, bmpFH);
		BITMAPINFOHEADER::Write(file, bmpIH);

		Write(file, data);

		file.close();
	}
};