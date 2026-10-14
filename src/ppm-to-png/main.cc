#include <stdint.h>
#include <stdio.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb/stb_image_write.h>

#include <string.hh>

#include <inttypes.h>

int main(int argc, char** argv)
{
	if (argc < 2)
		return 1;

	mc::string filename(argv[1]);

	FILE* f = fopen(filename.data(), "rb");
	if (f)
	{
		char magic[3];
		fread(magic, 1, sizeof(magic), f);
		if (strncmp(magic, "P3\n", 3) != 0)
		{
			fclose(f);
			return 1;
		}

		uint32_t w, h;
		fscanf(f, "%u %u\n255\n", &w, &h);
		uint8_t* img_buf = new uint8_t[w * h * 3 * sizeof(uint8_t)];
		uint32_t off {0};

		for (uint32_t j {0}; j < h; ++j)
		{
			for (uint32_t i {0}; i < w; ++i)
			{
				uint8_t r, g, b;
				fscanf(f, "%" SCNu8 " %" SCNu8 " %" SCNu8, &r, &g, &b);
				memcpy(img_buf + off, &r, sizeof(r));
				off += sizeof(r);
				memcpy(img_buf + off, &g, sizeof(g));
				off += sizeof(g);
				memcpy(img_buf + off, &b, sizeof(b));
				off += sizeof(b);

				// if (i < w - 1)
				// 	fseek(f, 1, SEEK_SET);
			}
			// fseek(f, 1, SEEK_SET);
		}

		fclose(f);

		filename.resize(filename.size() - 4);
		filename += ".png";

		stbi_write_png(filename.data(), w, h, 3, img_buf, sizeof(uint8_t) * 3 * w);
	}

	return 0;
}