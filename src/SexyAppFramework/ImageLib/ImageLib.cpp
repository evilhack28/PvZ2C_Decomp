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

namespace ImageLib
{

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
