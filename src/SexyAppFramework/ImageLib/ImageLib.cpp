//
//  ImageLib.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-29.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/Buffer.h"
#include "SexyAppFramework/PakLib/PakInterface.h"
#include <EASTL/algorithm.h>

extern "C"
{
#include "SexyAppFramework/ImageLib/png/png.h"
#include "SexyAppFramework/ImageLib/jpeg/jpeglib.h"
#include "SexyAppFramework/ImageLib/jpeg/jerror.h"
}

#include "SexyAppFramework/ImageLib/ImageLib.h"
#include "SexyAppFramework/ImageLib/ImagePNG.h"
#include "SexyAppFramework/ImageLib/ImageJPEG.h"

using namespace ImageLib;

/////////////// Lifecycle ///////////////

Image::Image()
{
	mWidth = 0;
	mHeight = 0;
	mBits = NULL;
	mOriginalSizeBytes = 0;
}

Image::Image(Image* theImage)
{
	mWidth = theImage->mWidth;
	mHeight = theImage->mHeight;
	mBits = new uint32[mWidth * mHeight];
	memcpy(mBits, theImage->GetBits(), mWidth * mHeight * 4);
	mOriginalSizeBytes = theImage->mOriginalSizeBytes;
}

Image::~Image()
{
	delete[] mBits;
}

/////////////// Accessors ///////////////

int Image::GetWidth()
{
	return mWidth;
}

int Image::GetHeight()
{
	return mHeight;
}

uint32* Image::GetBits()
{
	return mBits;
}

/////////////// PNG ///////////////

static void png_pak_read_data(png_structp png_ptr, png_bytep data, png_size_t length)
{
	png_size_t check = p_fread(data, 1, length, (PFILE*)png_ptr->io_ptr);
	if (check != length)
		png_error(png_ptr, "Read Error");
}

static void png_buffer_read_data(png_structp png_ptr, png_bytep data, png_size_t length)
{
	const Sexy::Buffer* aBuffer = (const Sexy::Buffer*)png_ptr->io_ptr;
	png_size_t check = eastl::min_alt(length, (png_size_t)aBuffer->GetBytesAvailable());
	aBuffer->ReadBytes(data, length);
	if (check != length)
		png_error(png_ptr, "Read Error");
}

ImageLib::Image* GetTGAImage(const std::string& theFileName, int thePakLibSearchOrder);

namespace ImageLib
{

int gAlphaComposeColor = 0xFFFFFF;
bool gAutoLoadAlpha = true;
std::string gColorFileName = "";
std::string gAlphaFileName = "";

void PngError(png_structp ptr, png_const_charp err)
{
	puts(err);
}

Image* GetPNGImage(png_structp png_ptr, png_infop info_ptr)
{
	png_uint_32 width, height;
	int bit_depth, color_type, interlace_type;

	png_read_info(png_ptr, info_ptr);
	png_get_IHDR(png_ptr, info_ptr, &width, &height, &bit_depth, &color_type, &interlace_type, NULL, NULL);

	png_set_expand(png_ptr);
	png_set_filler(png_ptr, 0xff, PNG_FILLER_AFTER);
	png_set_palette_to_rgb(png_ptr);
	png_set_gray_to_rgb(png_ptr);
	png_set_bgr(png_ptr);

	uint32* aBits = new uint32[width * height];
	uint32* anAddr = aBits;
	for (png_uint_32 i = 0; i < height; i++)
	{
		png_read_rows(png_ptr, (png_bytepp)&anAddr, NULL, 1);
		anAddr += width;
	}

	png_read_end(png_ptr, info_ptr);
	png_destroy_read_struct(&png_ptr, &info_ptr, NULL);

	Image* anImage = new Image();
	anImage->mWidth = width;
	anImage->mHeight = height;
	anImage->mBits = aBits;
	return anImage;
}

Image* GetPNGImage(const std::string& theFileName, int thePakLibSearchOrder)
{
	PFILE* fp = p_fopen(theFileName.c_str(), "rb", thePakLibSearchOrder);
	if (fp == NULL)
		return NULL;

	png_structp png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
	png_set_read_fn(png_ptr, (png_voidp)fp, png_pak_read_data);
	if (png_ptr == NULL)
	{
		p_fclose(fp);
		return NULL;
	}

	png_ptr->error_fn = PngError;

	png_infop info_ptr = png_create_info_struct(png_ptr);
	if (info_ptr == NULL)
	{
		p_fclose(fp);
		png_destroy_read_struct(&png_ptr, NULL, NULL);
		return NULL;
	}

	if (setjmp(png_ptr->jmpbuf))
	{
		png_destroy_read_struct(&png_ptr, &info_ptr, NULL);
		p_fclose(fp);
		return NULL;
	}

	Image* anImage = GetPNGImage(png_ptr, info_ptr);
	p_fclose(fp);
	return anImage;
}

Image* GetPNGImage(const Sexy::Buffer* buffer)
{
	png_structp png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
	if (png_ptr == NULL)
		return NULL;

	png_set_read_fn(png_ptr, (png_voidp)buffer, png_buffer_read_data);
	png_ptr->error_fn = PngError;

	png_infop info_ptr = png_create_info_struct(png_ptr);
	if (info_ptr == NULL)
	{
		png_destroy_read_struct(&png_ptr, NULL, NULL);
		return NULL;
	}

	if (setjmp(png_ptr->jmpbuf))
	{
		png_destroy_read_struct(&png_ptr, &info_ptr, NULL);
		return NULL;
	}

	return GetPNGImage(png_ptr, info_ptr);
}

bool WritePNGImage(const std::string& theFileName, Image* theImage, int theDPI)
{
	png_structp png_ptr;
	png_infop info_ptr;

	FILE* fp;

	if ((fp = fopen(theFileName.c_str(), "wb")) == NULL)
		return false;

	png_ptr = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
	if (png_ptr == NULL)
	{
		fclose(fp);
		return false;
	}

	info_ptr = png_create_info_struct(png_ptr);
	if (info_ptr == NULL)
	{
		fclose(fp);
		png_destroy_write_struct(&png_ptr, NULL);
		return false;
	}

	if (setjmp(png_ptr->jmpbuf))
	{
		png_destroy_write_struct(&png_ptr, &info_ptr);
		fclose(fp);
		return false;
	}

	png_init_io(png_ptr, fp);

	png_color_8 sig_bit;
	sig_bit.red = 8;
	sig_bit.green = 8;
	sig_bit.blue = 8;
	sig_bit.alpha = 8;
	png_set_sBIT(png_ptr, info_ptr, &sig_bit);

	png_set_IHDR(png_ptr, info_ptr, theImage->mWidth, theImage->mHeight, 8, PNG_COLOR_TYPE_RGB_ALPHA, PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_BASE, PNG_FILTER_TYPE_BASE);

	if (theDPI)
	{
		const float inchesPerMeter = 39.370079f;
		float pixelsPerMeter = theDPI * inchesPerMeter;
		png_set_pHYs(png_ptr, info_ptr, (png_uint_32)pixelsPerMeter, (png_uint_32)pixelsPerMeter, 1);
	}

	png_write_info(png_ptr, info_ptr);

	for (int i = 0; i < theImage->mHeight; i++)
	{
		png_bytep aRowPtr = (png_bytep)(theImage->mBits + i * theImage->mWidth);
		png_write_rows(png_ptr, &aRowPtr, 1);
	}

	png_write_end(png_ptr, info_ptr);
	png_destroy_write_struct(&png_ptr, &info_ptr);
	fclose(fp);

	return true;
}

bool LoadPNGToTextureAlpha(PFILE* fp, int expected_width, int expected_height, uint8* pBits, uint32 Pitch)
{
	png_structp png_ptr;
	png_infop info_ptr;
	png_uint_32 width, height;
	int bit_depth, color_type, interlace_type;

	png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
	png_set_read_fn(png_ptr, (png_voidp)fp, png_pak_read_data);
	if (png_ptr == NULL)
		return false;

	info_ptr = png_create_info_struct(png_ptr);
	if (info_ptr == NULL)
	{
		png_destroy_read_struct(&png_ptr, NULL, NULL);
		return false;
	}

	if (setjmp(png_ptr->jmpbuf))
	{
		png_destroy_read_struct(&png_ptr, &info_ptr, NULL);
		return false;
	}

	png_read_info(png_ptr, info_ptr);
	png_get_IHDR(png_ptr, info_ptr, &width, &height, &bit_depth, &color_type, &interlace_type, NULL, NULL);
	png_set_expand(png_ptr);
	png_set_filler(png_ptr, 0xff, PNG_FILLER_AFTER);
	png_set_palette_to_rgb(png_ptr);
	png_set_gray_to_rgb(png_ptr);
	png_set_bgr(png_ptr);

	uint32* aBits = new uint32[width];
	uint32* anAddr = aBits;
	uint8* texBits = pBits;
	for (png_uint_32 i = 0; i < height; i++)
	{
		png_read_rows(png_ptr, (png_bytepp)&anAddr, NULL, 1);
		for (png_uint_32 j = 0; j < width; ++j)
			texBits[4 * j] = aBits[j];
		texBits += Pitch;
	}

	delete[] aBits;
	png_read_end(png_ptr, info_ptr);
	png_destroy_read_struct(&png_ptr, &info_ptr, NULL);

	return true;
}

}

/////////////// JPEG ///////////////

typedef struct {
	struct jpeg_source_mgr pub;

	PFILE* infile;
	JOCTET* buffer;
	boolean start_of_file;
} pak_source_mgr;

typedef pak_source_mgr* pak_src_ptr;

#define INPUT_BUF_SIZE 4096

static void init_source(j_decompress_ptr cinfo)
{
	pak_src_ptr src = (pak_src_ptr)cinfo->src;
	src->start_of_file = TRUE;
}

static boolean fill_input_buffer(j_decompress_ptr cinfo)
{
	pak_src_ptr src = (pak_src_ptr)cinfo->src;
	size_t nbytes = p_fread(src->buffer, 1, INPUT_BUF_SIZE, src->infile);

	if (nbytes <= 0)
	{
		if (src->start_of_file)
			ERREXIT(cinfo, JERR_INPUT_EMPTY);
		WARNMS(cinfo, JWRN_JPEG_EOF);
		src->buffer[0] = (JOCTET)0xFF;
		src->buffer[1] = (JOCTET)JPEG_EOI;
		nbytes = 2;
	}

	src->pub.next_input_byte = src->buffer;
	src->pub.bytes_in_buffer = nbytes;
	src->start_of_file = FALSE;

	return TRUE;
}

static void skip_input_data(j_decompress_ptr cinfo, long num_bytes)
{
	pak_src_ptr src = (pak_src_ptr)cinfo->src;

	if (num_bytes > 0)
	{
		while (num_bytes > (long)src->pub.bytes_in_buffer)
		{
			num_bytes -= (long)src->pub.bytes_in_buffer;
			fill_input_buffer(cinfo);
		}
		src->pub.next_input_byte += (size_t)num_bytes;
		src->pub.bytes_in_buffer -= (size_t)num_bytes;
	}
}

static void term_source(j_decompress_ptr cinfo)
{
}

namespace ImageLib
{

void jpeg_pak_src(j_decompress_ptr cinfo, PFILE* infile)
{
	pak_src_ptr src;

	if (cinfo->src == NULL)
	{
		cinfo->src = (struct jpeg_source_mgr*)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_PERMANENT, sizeof(pak_source_mgr));
		src = (pak_src_ptr)cinfo->src;
		src->buffer = (JOCTET*)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_PERMANENT, INPUT_BUF_SIZE * sizeof(JOCTET));
	}

	src = (pak_src_ptr)cinfo->src;
	src->pub.init_source = init_source;
	src->pub.fill_input_buffer = fill_input_buffer;
	src->pub.skip_input_data = skip_input_data;
	src->pub.resync_to_restart = jpeg_resync_to_restart;
	src->pub.term_source = term_source;
	src->infile = infile;
	src->pub.bytes_in_buffer = 0;
	src->pub.next_input_byte = NULL;
}

}

static bool ReadJPEGImage(Image* theImage, jpeg_decompress_struct* cinfo)
{
	jpeg_read_header(cinfo, TRUE);
	jpeg_start_decompress(cinfo);

	theImage->mWidth = cinfo->output_width;
	theImage->mHeight = cinfo->output_height;
	uint32* q = new uint32[cinfo->output_width * cinfo->output_height];
	theImage->mBits = q;

	int row_stride = cinfo->output_width * cinfo->output_components;
	JSAMPARRAY buffer = (*cinfo->mem->alloc_sarray)((j_common_ptr)cinfo, JPOOL_IMAGE, row_stride, 1);

	if (cinfo->output_components == 1)
	{
		while (cinfo->output_scanline < cinfo->output_height)
		{
			jpeg_read_scanlines(cinfo, buffer, 1);

			uchar* p = *buffer;
			for (uint i = 0; i < cinfo->output_width; i++)
			{
				int r = *p++;
				*q++ = 0xFF000000 | (r << 16) | (r << 8) | (r);
			}
		}
	}
	else
	{
		while (cinfo->output_scanline < cinfo->output_height)
		{
			jpeg_read_scanlines(cinfo, buffer, 1);

			uchar* p = *buffer;
			for (uint i = 0; i < cinfo->output_width; i++)
			{
				int r = *p++;
				int g = *p++;
				int b = *p++;
				*q++ = 0xFF000000 | (r << 16) | (g << 8) | (b);
			}
		}
	}

	return jpeg_finish_decompress(cinfo);
}

namespace ImageLib
{

struct BufferSource
{
	BufferSource(const Sexy::Buffer* buffer, jpeg_decompress_struct* cinfo)
	{
		if (cinfo->src == NULL)
			cinfo->src = (jpeg_source_mgr*)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_PERMANENT, sizeof(jpeg_source_mgr));
		jpeg_source_mgr* src = cinfo->src;
		src->init_source = InitSource;
		src->fill_input_buffer = FillInputBuffer;
		src->skip_input_data = SkipInputData;
		src->resync_to_restart = jpeg_resync_to_restart;
		src->term_source = TermSource;
		src->bytes_in_buffer = buffer->GetDataLen();
		src->next_input_byte = buffer->GetDataPtr();
	}

	~BufferSource()
	{
	}

	static void InitSource(jpeg_decompress_struct* cinfo)
	{
	}

	static boolean FillInputBuffer(jpeg_decompress_struct* cinfo)
	{
		static JOCTET mybuffer[4];
		WARNMS(cinfo, JWRN_JPEG_EOF);
		mybuffer[0] = (JOCTET)0xFF;
		mybuffer[1] = (JOCTET)JPEG_EOI;
		cinfo->src->bytes_in_buffer = 2;
		cinfo->src->next_input_byte = mybuffer;
		return TRUE;
	}

	static void SkipInputData(jpeg_decompress_struct* cinfo, long num_bytes)
	{
		jpeg_source_mgr* src = cinfo->src;

		if (num_bytes > 0)
		{
			while (num_bytes > (long)src->bytes_in_buffer)
			{
				num_bytes -= (long)src->bytes_in_buffer;
				src->fill_input_buffer(cinfo);
			}
			src->next_input_byte += (size_t)num_bytes;
			src->bytes_in_buffer -= (size_t)num_bytes;
		}
	}

	static void TermSource(jpeg_decompress_struct* cinfo)
	{
	}
};

void jpeg_pak_src(j_decompress_ptr cinfo, PFILE* infile);

Image* GetJPEGImage(const std::string& theFileName, int thePakLibSearchOrder)
{
	PFILE* fp = p_fopen(theFileName.c_str(), "rb", thePakLibSearchOrder);
	if (fp == NULL)
		return NULL;

	Image* anImage = new Image();
	jpeg_decompress_struct cinfo;
	ErrorHandler jerr(&cinfo);

	if (setjmp(jerr.setjmp_buffer))
	{
		jpeg_destroy_decompress(&cinfo);
		delete anImage;
		p_fclose(fp);
		return NULL;
	}

	jpeg_create_decompress(&cinfo);
	jpeg_pak_src(&cinfo, fp);
	ReadJPEGImage(anImage, &cinfo);
	jpeg_destroy_decompress(&cinfo);
	p_fclose(fp);
	return anImage;
}

Image* GetJPEGImage(const Sexy::Buffer* buffer)
{
	Image* anImage = new Image();
	jpeg_decompress_struct cinfo;
	ErrorHandler jerr(&cinfo);

	if (setjmp(jerr.setjmp_buffer))
	{
		jpeg_destroy_decompress(&cinfo);
		delete anImage;
		return NULL;
	}

	jpeg_create_decompress(&cinfo);
	BufferSource aSource(buffer, &cinfo);
	ReadJPEGImage(anImage, &cinfo);
	jpeg_destroy_decompress(&cinfo);
	return anImage;
}

void SetJpegTable(j_compress_ptr cinfo, int which_tbl, const uchar quantTables[][64], int quality);

bool WriteJPEGImage(const std::string& theFileName, Image* theImage, int theQuality)
{
	const uchar LUM_QUANT[12][64] = {
		{ 20, 16, 25, 39, 50, 46, 62, 68, 16, 18, 23, 38, 38, 53, 65, 68, 25, 23, 31, 38, 53, 65, 68, 68, 39, 38, 38, 53, 65, 68, 68, 68, 50, 38, 53, 65, 68, 68, 68, 68, 46, 53, 65, 68, 68, 68, 68, 68, 62, 65, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68 },
		{ 20, 16, 25, 39, 50, 46, 62, 68, 16, 18, 23, 38, 38, 53, 65, 68, 25, 23, 31, 38, 53, 65, 68, 68, 39, 38, 38, 53, 65, 68, 68, 68, 50, 38, 53, 65, 68, 68, 68, 68, 46, 53, 65, 68, 68, 68, 68, 68, 62, 65, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68 },
		{ 18, 14, 14, 21, 30, 35, 34, 39, 14, 16, 16, 19, 26, 24, 30, 39, 14, 16, 17, 21, 24, 34, 46, 62, 21, 19, 21, 26, 33, 48, 62, 65, 30, 26, 24, 33, 51, 65, 65, 65, 35, 24, 34, 48, 65, 65, 65, 65, 34, 30, 46, 62, 65, 65, 65, 65, 39, 39, 62, 65, 65, 65, 65, 65 },
		{ 16, 11, 11, 16, 23, 27, 31, 30, 11, 12, 12, 15, 20, 23, 23, 30, 11, 12, 13, 16, 23, 26, 35, 47, 16, 15, 16, 23, 26, 37, 47, 64, 23, 20, 23, 26, 39, 51, 64, 64, 27, 23, 26, 37, 51, 64, 64, 64, 31, 23, 35, 47, 64, 64, 64, 64, 30, 30, 47, 64, 64, 64, 64, 64 },
		{ 12, 8, 8, 12, 17, 21, 24, 23, 8, 9, 9, 11, 15, 19, 18, 23, 8, 9, 10, 12, 19, 20, 27, 36, 12, 11, 12, 21, 20, 28, 36, 53, 17, 15, 19, 20, 30, 39, 51, 59, 21, 19, 20, 28, 39, 51, 59, 59, 24, 18, 27, 36, 51, 59, 59, 59, 23, 23, 36, 53, 59, 59, 59, 59 },
		{ 8, 6, 6, 8, 12, 14, 16, 17, 6, 6, 6, 8, 10, 13, 12, 15, 6, 6, 7, 8, 13, 14, 18, 24, 8, 8, 8, 14, 13, 19, 24, 35, 12, 10, 13, 13, 20, 26, 34, 14, 13, 14, 19, 26, 34, 39, 39, 16, 12, 18, 24, 34, 39, 39, 39, 17, 15, 24, 35, 39, 39, 39, 39 },
		{ 8, 6, 6, 8, 12, 14, 16, 17, 6, 6, 6, 8, 10, 13, 12, 15, 6, 6, 7, 8, 13, 14, 18, 24, 8, 8, 8, 14, 13, 19, 24, 35, 12, 10, 13, 13, 20, 26, 34, 14, 13, 14, 19, 26, 34, 39, 39, 16, 12, 18, 24, 34, 39, 39, 39, 17, 15, 24, 35, 39, 39, 39, 39 },
		{ 6, 4, 4, 6, 9, 11, 12, 16, 4, 5, 5, 6, 8, 10, 12, 12, 4, 5, 5, 6, 10, 12, 14, 19, 6, 6, 6, 11, 12, 15, 19, 28, 9, 8, 10, 12, 16, 20, 27, 31, 11, 10, 12, 15, 20, 27, 31, 31, 12, 12, 14, 19, 27, 31, 31, 31, 16, 12, 19, 28, 31, 31, 31, 31 },
		{ 4, 3, 3, 4, 6, 7, 8, 10, 3, 3, 3, 4, 5, 6, 8, 10, 3, 3, 3, 4, 6, 9, 12, 12, 4, 4, 4, 7, 9, 12, 12, 17, 6, 5, 6, 9, 12, 13, 17, 20, 7, 6, 9, 12, 13, 17, 20, 20, 8, 8, 12, 12, 17, 20, 20, 20, 10, 10, 12, 17, 20, 20, 20, 20 },
		{ 2, 2, 2, 2, 3, 4, 5, 6, 2, 2, 2, 2, 3, 4, 5, 6, 2, 2, 2, 2, 4, 5, 7, 9, 2, 2, 2, 4, 5, 7, 9, 12, 3, 3, 4, 5, 8, 10, 12, 1, 4, 4, 5, 7, 10, 12, 12, 12, 5, 5, 7, 9, 12, 12, 12, 12, 6, 6, 9, 12, 12, 12, 12, 12 },
		{ 1, 1, 1, 1, 2, 2, 2, 3, 1, 1, 1, 1, 2, 2, 2, 3, 1, 1, 1, 1, 2, 3, 4, 5, 1, 1, 1, 2, 3, 4, 5, 7, 2, 2, 2, 3, 4, 5, 7, 8, 2, 2, 3, 4, 5, 7, 8, 8, 2, 2, 4, 5, 7, 8, 8, 8, 3, 3, 5, 7, 8, 8, 8, 8 },
		{ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 1, 1, 1, 1, 1, 2, 2, 3, 1, 1, 1, 1, 2, 2, 3, 3, 1, 1, 1, 2, 2, 3, 3, 3, 1, 1, 2, 2, 3, 3, 3, 3 },
	};
	const uchar CHROM_QUANT[12][64] = {
		{ 21, 25, 32, 38, 54, 68, 68, 68, 25, 28, 24, 38, 54, 68, 68, 68, 32, 24, 32, 43, 66, 68, 68, 68, 38, 38, 43, 53, 68, 68, 68, 68, 54, 54, 66, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68 },
		{ 21, 25, 32, 38, 54, 68, 68, 68, 25, 28, 24, 38, 54, 68, 68, 68, 32, 24, 32, 43, 66, 68, 68, 68, 38, 38, 43, 53, 68, 68, 68, 68, 54, 54, 66, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68, 68 },
		{ 20, 19, 22, 27, 26, 33, 49, 62, 19, 25, 23, 22, 26, 33, 45, 56, 22, 23, 26, 29, 33, 39, 59, 65, 27, 22, 29, 36, 39, 51, 65, 65, 26, 26, 33, 39, 51, 62, 65, 65, 33, 33, 39, 51, 62, 65, 65, 65, 49, 45, 59, 65, 65, 65, 65, 65, 62, 56, 65, 65, 65, 65, 65, 65 },
		{ 17, 15, 17, 21, 20, 26, 38, 48, 15, 19, 18, 17, 20, 26, 35, 43, 17, 18, 20, 22, 26, 30, 46, 53, 21, 17, 22, 28, 30, 39, 53, 64, 20, 20, 26, 30, 39, 48, 64, 64, 26, 26, 30, 39, 48, 63, 64, 64, 38, 35, 46, 53, 64, 64, 64, 64, 48, 43, 53, 64, 64, 64, 64, 64 },
		{ 13, 11, 13, 16, 20, 20, 29, 37, 11, 14, 14, 14, 16, 20, 26, 32, 13, 14, 15, 17, 20, 23, 35, 40, 16, 14, 17, 21, 23, 30, 40, 50, 20, 16, 20, 23, 30, 37, 50, 59, 20, 20, 23, 30, 37, 48, 59, 59, 29, 26, 35, 40, 50, 59, 59, 59, 37, 32, 40, 50, 59, 59, 59, 59 },
		{ 9, 8, 9, 11, 14, 17, 19, 24, 8, 10, 9, 11, 14, 13, 17, 22, 9, 9, 13, 14, 13, 15, 23, 26, 11, 11, 14, 14, 15, 20, 26, 33, 14, 14, 13, 15, 20, 24, 33, 39, 17, 13, 15, 20, 24, 32, 39, 39, 19, 17, 23, 26, 33, 39, 39, 39, 24, 22, 26, 33, 39, 39, 39, 39 },
		{ 8, 9, 16, 29, 32, 38, 38, 38, 9, 14, 20, 26, 38, 38, 38, 38, 16, 20, 21, 38, 38, 38, 38, 38, 29, 26, 38, 38, 38, 38, 38, 38, 32, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38 },
		{ 7, 7, 13, 24, 26, 31, 31, 31, 7, 12, 16, 21, 31, 31, 31, 31, 13, 16, 17, 31, 31, 31, 31, 31, 24, 21, 31, 31, 31, 31, 31, 31, 26, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31 },
		{ 4, 5, 8, 15, 20, 20, 20, 20, 5, 7, 10, 14, 20, 20, 20, 20, 8, 10, 14, 20, 20, 20, 20, 20, 15, 14, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20 },
		{ 3, 3, 5, 9, 13, 15, 15, 15, 3, 4, 6, 11, 14, 12, 12, 12, 5, 6, 9, 14, 12, 12, 12, 12, 9, 11, 14, 12, 12, 12, 12, 12, 13, 14, 12, 12, 12, 12, 12, 12, 15, 12, 12, 12, 12, 12, 12, 12, 15, 12, 12, 12, 12, 12, 12, 12, 15, 12, 12, 12, 12, 12, 12, 12 },
		{ 1, 1, 2, 5, 7, 8, 8, 8, 1, 2, 3, 5, 8, 8, 8, 8, 2, 3, 4, 8, 8, 8, 8, 8, 5, 5, 8, 8, 8, 8, 8, 8, 7, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8 },
		{ 1, 1, 1, 2, 2, 3, 3, 3, 1, 1, 1, 2, 3, 3, 3, 3, 1, 1, 1, 3, 3, 3, 3, 3, 2, 2, 3, 3, 3, 3, 3, 3, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3 },
	};

	FILE* fp;
	if ((fp = fopen(theFileName.c_str(), "wb")) == NULL)
		return false;

	jpeg_compress_struct cinfo;
	ErrorHandler jerr(&cinfo);

	if (setjmp(jerr.setjmp_buffer))
	{
		jpeg_destroy_compress(&cinfo);
		fclose(fp);
		return false;
	}

	jpeg_create_compress(&cinfo);

	cinfo.image_width = theImage->mWidth;
	cinfo.image_height = theImage->mHeight;
	cinfo.input_components = 3;
	cinfo.in_color_space = JCS_RGB;
	jpeg_set_defaults(&cinfo);
	cinfo.optimize_coding = 1;
	jpeg_set_colorspace(&cinfo, JCS_YCbCr);
	SetJpegTable(&cinfo, 0, LUM_QUANT, theQuality);
	SetJpegTable(&cinfo, 1, CHROM_QUANT, theQuality);

	if (theQuality > 50)
	{
		cinfo.comp_info->h_samp_factor = 1;
		cinfo.comp_info->v_samp_factor = 1;
	}

	jpeg_stdio_dest(&cinfo, fp);
	jpeg_start_compress(&cinfo, TRUE);

	int row_stride = theImage->GetWidth() * 3;
	uchar* aTempBuffer = new uchar[row_stride];
	uint32* aSrcPtr = theImage->mBits;

	for (int aRow = 0; aRow < theImage->mHeight; aRow++)
	{
		uchar* aDest = aTempBuffer;
		for (int aCol = 0; aCol < theImage->mWidth; aCol++)
		{
			ulong src = *(aSrcPtr++);
			*aDest++ = (src >> 16) & 0xFF;
			*aDest++ = (src >> 8) & 0xFF;
			*aDest++ = src & 0xFF;
		}
		jpeg_write_scanlines(&cinfo, &aTempBuffer, 1);
	}

	delete[] aTempBuffer;
	jpeg_finish_compress(&cinfo);
	jpeg_destroy_compress(&cinfo);
	fclose(fp);
	return true;
}

/////////////// Image ///////////////

bool WriteTGAImage(const std::string& theFileName, Image* theImage)
{
	FILE* aTGAFile = fopen(theFileName.c_str(), "wb");
	if (aTGAFile == NULL)
		return false;

	uchar aHeaderIDLen = 0;
	fwrite(&aHeaderIDLen, sizeof(uchar), 1, aTGAFile);

	uchar aColorMapType = 0;
	fwrite(&aColorMapType, sizeof(uchar), 1, aTGAFile);

	uchar anImageType = 2;
	fwrite(&anImageType, sizeof(uchar), 1, aTGAFile);

	ushort aFirstEntryIdx = 0;
	fwrite(&aFirstEntryIdx, sizeof(ushort), 1, aTGAFile);

	ushort aColorMapLen = 0;
	fwrite(&aColorMapLen, sizeof(ushort), 1, aTGAFile);

	uchar aColorMapEntrySize = 0;
	fwrite(&aColorMapEntrySize, sizeof(uchar), 1, aTGAFile);

	ushort anXOrigin = 0;
	fwrite(&anXOrigin, sizeof(ushort), 1, aTGAFile);

	ushort aYOrigin = 0;
	fwrite(&aYOrigin, sizeof(ushort), 1, aTGAFile);

	ushort anImageWidth = theImage->mWidth;
	fwrite(&anImageWidth, sizeof(ushort), 1, aTGAFile);

	ushort anImageHeight = theImage->mHeight;
	fwrite(&anImageHeight, sizeof(ushort), 1, aTGAFile);

	uchar aBitCount = 32;
	fwrite(&aBitCount, sizeof(uchar), 1, aTGAFile);

	uchar anImageDescriptor = 8 | (1 << 5);
	fwrite(&anImageDescriptor, sizeof(uchar), 1, aTGAFile);

	fwrite(theImage->mBits, 4, theImage->mWidth * theImage->mHeight, aTGAFile);

	fclose(aTGAFile);

	return true;
}

static Image* GetImage_Phys(const std::string& theFileName, bool lookForAlphaImage, int thePakLibSearchOrder)
{
	if (!gAutoLoadAlpha)
		lookForAlphaImage = false;

	int aLastDotPos = theFileName.rfind('.');
	int aLastSlashPos = std::max((int)theFileName.rfind('\\'), (int)theFileName.rfind('/'));

	std::string anExt;
	std::string aFilename;

	if (aLastDotPos > aLastSlashPos)
	{
		anExt = theFileName.substr(aLastDotPos, theFileName.length() - aLastDotPos);
		aFilename = theFileName.substr(0, aLastDotPos);
	}
	else
		aFilename = theFileName;

	Image* anImage = NULL;

	gColorFileName = "";

	if ((anImage == NULL) && ((stricmp(anExt.c_str(), ".tga") == 0) || (anExt.length() == 0)))
	{
		gColorFileName = aFilename + ".tga";
		anImage = ::GetTGAImage(gColorFileName, thePakLibSearchOrder);
	}

	if ((anImage == NULL) && ((stricmp(anExt.c_str(), ".jpg") == 0) || (anExt.length() == 0)))
	{
		gColorFileName = aFilename + ".jpg";
		anImage = GetJPEGImage(gColorFileName, thePakLibSearchOrder);
	}

	if ((anImage == NULL) && ((stricmp(anExt.c_str(), ".png") == 0) || (anExt.length() == 0)))
	{
		gColorFileName = aFilename + ".png";
		anImage = GetPNGImage(gColorFileName, thePakLibSearchOrder);
	}

	// Check for alpha images
	Image* anAlphaImage = NULL;
	if (lookForAlphaImage)
	{
		std::string anOldColorFileName = gColorFileName;
		// Check _ImageName
		anAlphaImage = GetImage(theFileName.substr(0, aLastSlashPos + 1) + "_" +
			theFileName.substr(aLastSlashPos + 1, theFileName.length() - aLastSlashPos - 1), false, thePakLibSearchOrder);

		// Check ImageName_
		if (anAlphaImage == NULL)
			anAlphaImage = GetImage(theFileName + "_", false, thePakLibSearchOrder);

		gAlphaFileName = gColorFileName;
		gColorFileName = anOldColorFileName;
	}

	// Compose alpha channel with image
	if (anAlphaImage != NULL)
	{
		if (anImage != NULL)
		{
			if ((anImage->mWidth == anAlphaImage->mWidth) &&
				(anImage->mHeight == anAlphaImage->mHeight))
			{
				uint32* aBits1 = anImage->mBits;
				uint32* aBits2 = anAlphaImage->mBits;
				int aSize = anImage->mWidth * anImage->mHeight;

				for (int i = 0; i < aSize; i++)
				{
					*aBits1 = (*aBits1 & 0x00FFFFFF) | ((*aBits2 & 0xFF) << 24);
					++aBits1;
					++aBits2;
				}
			}

			delete anAlphaImage;
		}
		else if (gAlphaComposeColor == 0xFFFFFF)
		{
			anImage = anAlphaImage;

			uint32* aBits1 = anImage->mBits;

			int aSize = anImage->mWidth * anImage->mHeight;
			for (int i = 0; i < aSize; i++)
			{
				*aBits1 = (0x00FFFFFF) | ((*aBits1 & 0xFF) << 24);
				++aBits1;
			}
		}
		else
		{
			const int aColor = gAlphaComposeColor;
			anImage = anAlphaImage;

			uint32* aBits1 = anImage->mBits;

			int aSize = anImage->mWidth * anImage->mHeight;
			for (int i = 0; i < aSize; i++)
			{
				*aBits1 = aColor | ((*aBits1 & 0xFF) << 24);
				++aBits1;
			}
		}
	}

	return anImage;
}

Image* GetImage(const std::string& theFileName, bool lookForAlphaImage, int thePakLibSearchOrder)
{
	if (thePakLibSearchOrder == -1)
		thePakLibSearchOrder = p_GetFileSearchOrder();

	if (thePakLibSearchOrder)
	{
		return GetImage_Phys(theFileName, lookForAlphaImage, thePakLibSearchOrder);
	}

	Image* anImage = GetImage_Phys(theFileName, lookForAlphaImage, PSEARCH_JUST_PAK);
	if (!anImage)
	{
		return GetImage_Phys(theFileName, lookForAlphaImage, PSEARCH_JUST_FILES);
	}

	return anImage;
}
Image* GetImage(const Sexy::Buffer* buffer)
{
	Image* anImage = GetPNGImage(buffer);
	if (anImage == NULL)
		anImage = GetJPEGImage(buffer);
	if (anImage != NULL)
		anImage->mOriginalSizeBytes = buffer->GetDataLen();
	return anImage;
}

}
