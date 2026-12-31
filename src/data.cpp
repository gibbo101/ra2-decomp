// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#define DIRECTDRAW_VERSION 0x0300
#include "always.h"
#include <d3d.h>
#include "data.h"
#include "abuffer.h"
#include "ccfile.h"
#include "filesystem.h"
#include "wstring.h"
#include "zbuffer.h"
#include <new.h>

// SYNTHETIC: GAMEMD 0x004A3250 SYMBOL
// _$E2

HINSTANCE LanguageResources;

extern LPDIRECTDRAW2 DirectDraw2Object;
extern LPDIRECT3DDEVICE2 Direct3DDevice;
#pragma comment(lib, "dxguid.lib")
EXTERN_C const GUID IID_IDirect3DTexture2;
LPDIRECTDRAWSURFACE D3DRenderTarget;

static DWORD Texture3DSurfaceCaps[3] = {
	DDSCAPS_VIDEOMEMORY | DDSCAPS_TEXTURE,
	DDSCAPS_VIDEOMEMORY | DDSCAPS_ZBUFFER,
	DDSCAPS_VIDEOMEMORY | DDSCAPS_TEXTURE
};

#include "texture3d.h"
#include "tex3dtyp.hh"

extern Texture3D * RadialTexture;
extern Texture3D * Direct3DZBuffer;
extern Texture3D * OverrideTexture;

void * __fastcall Load_Cached_Or_Allocated_File_Wstring(Wstring const & name, bool * loaded);

// FUNCTION: GAMEMD 0x004A3270
Texture3D::Texture3D(int width, int height, int type)
{
	Type = type;
	Surface = NULL;
	Texture = NULL;
	memset(&Desc, '\0', sizeof(Desc));
	Desc.dwSize = sizeof(DDSURFACEDESC);
	Desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
	Desc.ddsCaps.dwCaps = Texture3DSurfaceCaps[type];
	Desc.dwWidth = width;
	Desc.dwHeight = height;
	if (type == TEXTURE3D_ZBUFFER) {
		Desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_ZBUFFERBITDEPTH;
		Desc.dwZBufferBitDepth = 16;
	}

	if (DirectDraw2Object != NULL) {
		if (DirectDraw2Object->CreateSurface(&Desc, &Surface, NULL) != 0) return;
	}

	if (Surface != NULL) {
		switch (type) {
			case TEXTURE3D_PIXELS:
			case TEXTURE3D_COPY:
				Surface->QueryInterface(IID_IDirect3DTexture2, (void **)&Texture);
				break;

			case TEXTURE3D_ZBUFFER:
				DDBLTFX fx;
				memset(&fx, '\0', sizeof(fx));
				fx.dwSize = sizeof(fx);
				fx.dwFillDepth = 0xFFFFFFFF;
				if (Surface->Blt(NULL, NULL, NULL, DDBLT_DEPTHFILL, &fx) != 0) return;
				break;
		}
	}
}

// FUNCTION: GAMEMD 0x004A3370
void Texture3D::Release_Surfaces(void)
{
	if (Texture != NULL) {
		Texture->Release();
		Texture = NULL;
	}
	if (Surface != NULL) {
		Surface->Release();
		Surface = NULL;
	}
}

// FUNCTION: GAMEMD 0x004A33A0
int Texture3D::Update_Surface(unsigned short * pixels)
{
	if (Surface == NULL) return(-1);

	if (Type == TEXTURE3D_COPY) {
		Texture3D * source = Direct3DZBuffer;
		if (source == NULL || source->Surface == NULL) return(-1);

		RECT rect;
		rect.right = 256;
		rect.bottom = 256;
		DDBLTFX fx;
		memset(&fx, '\0', sizeof(fx));
		rect.left = 0;
		rect.top = 0;
		fx.dwSize = sizeof(fx);
		return(Surface->Blt(NULL, source->Surface, &rect, DDBLT_ASYNC, &fx));
	}

	DDSURFACEDESC desc;
	memset(&desc, '\0', sizeof(desc));
	desc.dwSize = sizeof(desc);
	if (Surface->Lock(NULL, &desc, DDLOCK_WAIT | DDLOCK_WRITEONLY | DDLOCK_NOSYSLOCK, NULL) != 0) return(1);

	switch (Type) {
		case TEXTURE3D_PIXELS:
			if (pixels != NULL) {
				memcpy(desc.lpSurface, pixels, Desc.dwHeight * desc.lPitch);
			}
			break;

		case TEXTURE3D_ZBUFFER:
			if (DepthBuffer != NULL && AlphaBuffer != NULL) {
				unsigned short * dest = (unsigned short *)desc.lpSurface;
				unsigned int width = (unsigned int)desc.lPitch >> 1;
				unsigned int height = DepthBuffer->Get_Buffer_Height();
				for (unsigned int y = 0; y < height; y++) {
					unsigned short * depth = (unsigned short *)DepthBuffer->Get_Buffer_Offset(Point2D(0, y - DepthBuffer->Bounds.Y));
					unsigned short * alpha = (unsigned short *)AlphaBuffer->Get_Buffer_Offset(Point2D(0, y - AlphaBuffer->Bounds.Y));
					if (depth == NULL || alpha == NULL) break;
					for (unsigned int x = width; x > 0; x--) {
						if (*alpha >= 8) {
							*dest = *depth;
						} else {
							*dest = 0;
						}
						dest++;
						depth = (unsigned short *)DepthBuffer->Wrap_Overflow((unsigned int)(depth + 1));
						alpha = (unsigned short *)AlphaBuffer->Wrap_Overflow((unsigned int)(alpha + 1));
					}
				}
			}
			break;
	}

	return((Surface->Unlock(NULL) != 0) ? 2 : 0);
}

// FUNCTION: GAMEMD 0x004A35A0
void Triangle3D::Set_Color(int red, int green, int blue)
{
	DWORD color = (((((0xFFFFFF00 | red) << 8) | (green & 0xFF)) << 8) | (blue & 0xFF));
	Vertex[2].color = color;
	Vertex[1].color = color;
	Vertex[0].color = color;
	Vertex[2].specular = 0xFF000000;
	Vertex[1].specular = 0xFF000000;
	Vertex[0].specular = 0xFF000000;
}

// FUNCTION: GAMEMD 0x004A35F0
void Triangle3D::Set_Vertex(int index, float x, float y, float z, float u, float v)
{
	D3DTLVERTEX * vertex = &Vertex[index];
	vertex->sx = x;
	vertex->sy = y;
	vertex->sz = z;
	vertex->tu = u;
	vertex->tv = v;
	vertex->rhw = 1.0f;
}

// FUNCTION: GAMEMD 0x004A3630
Texture3DCache::Texture3DCache(void)
{
	Count = 0;
}

// FUNCTION: GAMEMD 0x004A3640
void Texture3DCache::Clear_Triangles(void)
{
	Count = 0;
}

// FUNCTION: GAMEMD 0x004A3650
void Texture3DCache::FUN_004A3650(void)
{
}

// FUNCTION: GAMEMD 0x004A3660
HRESULT Texture3DCache::Flush(LPDIRECTDRAWSURFACE target)
{
	int count = Count;
	Count = 0;

	if (target == NULL || RadialTexture == NULL || RadialTexture->Texture == NULL) return(-1);
	if (Direct3DZBuffer == NULL || Direct3DZBuffer->Surface == NULL) return(-1);

	HRESULT result;
	if (D3DRenderTarget != target) {
		if (D3DRenderTarget != NULL) {
			result = D3DRenderTarget->DeleteAttachedSurface(0, Direct3DZBuffer->Surface);
			if (result != D3D_OK) return(result);
			D3DRenderTarget = NULL;
		}
		result = target->AddAttachedSurface(Direct3DZBuffer->Surface);
		if (result != D3D_OK) return(result);
		result = Direct3DDevice->SetRenderTarget(target, 0);
		if (result != D3D_OK) return(result);
		D3DRenderTarget = target;
	}

	LPDIRECT3DTEXTURE2 texture;
	if (OverrideTexture != NULL) {
		texture = OverrideTexture->Texture;
	} else {
		texture = RadialTexture->Texture;
	}
	D3DTEXTUREHANDLE handle;
	result = texture->GetHandle(Direct3DDevice, &handle);
	if (result != D3D_OK) return(result);

	result = Direct3DDevice->SetRenderState(D3DRENDERSTATE_TEXTUREHANDLE, handle);
	if (result != D3D_OK) return(result);
	result = Direct3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE, TRUE);
	if (result != D3D_OK) return(result);
	result = Direct3DDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
	if (result != D3D_OK) return(result);

	result = Direct3DDevice->SetRenderState(D3DRENDERSTATE_TEXTUREMAG, D3DFILTER_LINEAR);
	result |= Direct3DDevice->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_ONE);
	result |= Direct3DDevice->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_ONE);
	result |= Direct3DDevice->SetRenderState(D3DRENDERSTATE_SPECULARENABLE, FALSE);
	result |= Direct3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
	result |= Direct3DDevice->SetRenderState(D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
	if (result != D3D_OK) return(result);

	for (int i = 0; i < count; i++) {
		result = Direct3DDevice->DrawPrimitive(D3DPT_TRIANGLELIST, D3DVT_TLVERTEX, &List[i], 3, 0);
		if (result != D3D_OK) break;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x004A3840
int Texture3DCache::Add(Triangle3D const & triangle)
{
	if (Count == ARRAY_SIZE(List)) return(1);
	List[Count] = triangle;
	Count++;
	return(0);
}

// FUNCTION: GAMEMD 0x004A3890
void * Load_Alloc_Data(FileClass & file)
{
	void * ptr = NULL;
	if (file.Is_Available()) {
		int size = file.Size();

		ptr = new char[size];
		if (ptr != NULL) {
			file.Read(ptr, size);
		}
	}
	return(ptr);
}

// FUNCTION: GAMEMD 0x004A38D0
void * FileSystem::LoadWholeFileEx(char const * name, bool & allocated)
{
	allocated = false;
	void * loaded = (void *)LoadFile(name, false);
	if (loaded != NULL) return(loaded);

	CCFileClass file(name);
	FileClass * stream = &file;
	void * ptr = NULL;
	if (stream->Is_Available()) {
		int size = stream->Size();
		ptr = new char[size];
		if (ptr != NULL) {
			stream->Read(ptr, size);
		}
	}
	allocated = (ptr != NULL);
	return(ptr);
}

// FUNCTION: GAMEMD 0x004A3970
void * __fastcall Load_Cached_Or_Allocated_File_Wstring(Wstring const & name, bool * loaded)
{
	char const * filename = name.text();
	*loaded = false;
	void * found = (void *)FileSystem::LoadFile(filename, false);
	if (found != NULL) return(found);

	CCFileClass file(filename);
	FileClass * stream = &file;
	void * ptr = NULL;
	if (stream->Is_Available()) {
		int size = stream->Size();
		ptr = new char[size];
		if (ptr != NULL) {
			stream->Read(ptr, size);
		}
	}
	*loaded = (ptr != NULL);
	return(ptr);
}

// FUNCTION: GAMEMD 0x004A3A10
int Load_Uncompress(FileClass & file, Buffer & uncomp_buff, Buffer & dest_buff, void * reserved_data)
{
	unsigned short	size;
	void	* sptr = uncomp_buff.Get_Buffer();
	void	* dptr = dest_buff.Get_Buffer();
	int	opened = false;
	CompHeaderType	header;

	if (!file.Is_Open()) {
		if (!file.Open()) {
			return(0);
		}
		opened = true;
	}

	file.Read(&size, sizeof(size));

	file.Read(&header, sizeof(header));
	size -= (unsigned short)sizeof(header);

	if (header.Skip) {
		size -= header.Skip;
		if (reserved_data) {
			file.Read(reserved_data, header.Skip);
		} else {
			file.Seek(header.Skip, SEEK_CUR);
		}
		header.Skip = 0;
	}

	if (uncomp_buff.Get_Buffer() == dest_buff.Get_Buffer()) {
		sptr = (char *)sptr + uncomp_buff.Get_Size()-(size+sizeof(header));
	}

	memmove(sptr, &header, sizeof(header));
	file.Read((char *)sptr + sizeof(header), size);

	size = (unsigned short) Uncompress_Data(sptr, dptr);

	if (opened) {
		file.Close();
	}
	return((int)size);
}

// FUNCTION: GAMEMD 0x004A3B30
char const * Fetch_String(int id)
{
	return(NULL);
}

// FUNCTION: GAMEMD 0x004A3B40
void const * Fetch_Resource(LPCSTR resname, LPCSTR restype)
{
	HRSRC handle = FindResource(LanguageResources, MAKEINTRESOURCE(resname), restype);
	if (handle == NULL) {
		return(NULL);
	}

	HGLOBAL rhandle = LoadResource(LanguageResources, handle);
	if (rhandle == NULL) {
		return(NULL);
	}

	return(LockResource(rhandle));
}

// FUNCTION: GAMEMD 0x004A3B80
int Load_Picture(FileClass & file, Buffer & scratchbuf, Buffer & destbuf, unsigned char * palette, PicturePlaneType )
{
	return(Load_Uncompress(file, scratchbuf, destbuf,  palette ) / 8000);
}

// FUNCTION: GAMEMD 0x004A3BB0
void * Hires_Load(FileClass & file)
{
	int 	length;
	void * return_ptr;

	if (file.Is_Available()) {
		length = file.Size();
		return_ptr = new char[length];
		file.Read(return_ptr, length);
		return(return_ptr);

	} else {
		return(NULL);
	}
}

// FUNCTION: GAMEMD 0x004A3BF0
bool Init_Language_Resources(bool show_error)
{
	return(true);
}

// FUNCTION: GAMEMD 0x004A3C00
void Get_Language_Version(char * version_string)
{
	version_string[0] = '\0';
}
