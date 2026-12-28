// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "hashtable.h"
#include "palette.h"
#include "hashstr.h"
#include "vector.h"
#include "scheme.h"
#include "_theater.h"
#include "_palette.h"
#include <cstring>

// FUNCTION: GAMEMD 0x00626020
PaletteClass::PaletteClass(RGBClass const & rgb)
{
	for (int index = 0; index < COLOR_COUNT; index++) {
		Palette[index] = rgb;
	}
}

// FUNCTION: GAMEMD 0x00626070
PaletteClass::PaletteClass(unsigned char * binary_palette)
{
	memcpy(&Palette[0], binary_palette, sizeof(Palette));
}

// FUNCTION: GAMEMD 0x006260A0
bool PaletteClass::operator == (PaletteClass const & palette) const
{
	if (this == &palette) return(true);
	return(memcmp(&Palette[0], &palette.Palette[0], sizeof(Palette)) == 0);
}

// FUNCTION: GAMEMD 0x006260D0
PaletteClass & PaletteClass::operator = (PaletteClass const & palette)
{
	if (this == &palette) return(*this);

	memcpy(&Palette[0], &palette.Palette[0], sizeof(Palette));
	return(*this);
}

// FUNCTION: GAMEMD 0x006260F0
void PaletteClass::Adjust(int ratio)
{
	for (int index = 0; index < COLOR_COUNT; index++) {
		Palette[index].Adjust(ratio, BlackColor);
	}
}

// FUNCTION: GAMEMD 0x00626120
void PaletteClass::Adjust(int ratio, PaletteClass const & palette)
{
	for (int index = 0; index < COLOR_COUNT; index++) {
		Palette[index].Adjust(ratio, palette[index]);
	}
}

// FUNCTION: GAMEMD 0x00626170
void PaletteClass::Partial_Adjust(int ratio, char *lut)
{
	for (int index = 0; index < COLOR_COUNT; index++) {
		if (lut[index]) {
			Palette[index].Adjust(ratio, BlackColor);
		}
	}
}

// FUNCTION: GAMEMD 0x006261B0
void PaletteClass::Partial_Adjust(int ratio, PaletteClass const & palette, char *lut)
{
	for (int index = 0; index < COLOR_COUNT; index++) {
		if (lut[index]) {
			Palette[index].Adjust(ratio, palette[index]);
		}
	}
}

// FUNCTION: GAMEMD 0x00626200
int PaletteClass::Closest_Color(RGBClass const & rgb) const
{
	int closest = 0;
	int value = -1;

	RGBClass const * ptr = &Palette[0];
	for (int index = 0; index < COLOR_COUNT; index++) {
		int difference = rgb.Difference(*ptr++);
		if (value == -1 || difference < value) {
			value = difference;
			closest = index;
		}
	}
	return(closest);
}

#include "filesystem.h"
#include "intensty.hh"

char const * SnowExtension = "SNO";
char const * TemperateExtension = "TEM";
char const * PaletteExtension = "PAL";

class SchemeNode
{
	public:
		SchemeNode(char const * name, DynamicVectorClass<ColorScheme *> * schemes);
		void Release(void);
		~SchemeNode(void);
		void Replace(DynamicVectorClass<ColorScheme *> * schemes);

		char Name[256];
		DynamicVectorClass<ColorScheme *> * Schemes;
};

// FUNCTION: GAMEMD 0x00626250
SchemeNode::SchemeNode(char const * name, DynamicVectorClass<ColorScheme *> * schemes)
{
	strcpy(Name, name);
	Schemes = schemes;
}

// FUNCTION: GAMEMD 0x00626290
SchemeNode::~SchemeNode(void)
{
	Release();
}

// FUNCTION: GAMEMD 0x006262F0
void SchemeNode::Replace(DynamicVectorClass<ColorScheme *> * schemes)
{
	Release();
	Schemes = schemes;
}

// FUNCTION: GAMEMD 0x00626370
void SchemeNode::Release(void)
{
	if (Schemes) {
		int count = Schemes->Count();
		for (int index = 0; index < count; index++) {
			delete (*Schemes)[index];
		}
		delete Schemes;
		Schemes = NULL;
	}
}

int SchemeHash(char const * str);

class SchemeLibrary
{
	public:
		SchemeLibrary(void);

		~SchemeLibrary(void);

		DynamicVectorClass<ColorScheme *> * Lookup(char const * name);
		DynamicVectorClass<ColorScheme *> * Generate(char const * name);
		void Add(char const * name);
		void Replace(char const * name);
		void Set_Mode(int mode);

		int Mode;
		DynamicVectorClass<char *> * Names;
		DynamicVectorClass<HSVClass> * Colors;
		HashTableClass<HashString, SchemeNode *> * Table;
};

SchemeLibrary * TheSchemeLibrary;

inline SchemeLibrary * Library(void)
{
	if (TheSchemeLibrary == NULL) {
		TheSchemeLibrary = new SchemeLibrary;
	}
	return(TheSchemeLibrary);
}

typedef HashTableClass<HashString, SchemeNode *> SchemeTable;
typedef HashObject<HashString, SchemeNode *> SchemeEntry;

template<typename K, typename V>
V * HashTableClass<K, V>::Find(const K & key)
{
	BucketType & bucket = Buckets[HashFunction(key) % NumBuckets];
	for (int index = bucket.Count() - 1; index >= 0; index--) {
		ObjectType * object = &bucket[index];
		if (object->Key == key) {
			return(&object->Value);
		}
	}
	return(NULL);
}

template<typename K, typename V>
K * HashTableClass<K, V>::Next(HashIterator * it)
{
	if (!it->OutOfBuckets) {
		while (it->BucketIndex < NumBuckets) {
			BucketType & bucket = Buckets[it->BucketIndex];
			while (it->InBucketIndex < bucket.Count()) {
				ObjectType * object = &bucket[it->InBucketIndex];
				it->InBucketIndex++;
				if (!!object->Key) {
					return(&object->Key);
				}
			}
			it->BucketIndex++;
			it->InBucketIndex = 0;
		}
		it->OutOfBuckets = true;
	}
	return(NULL);
}

template<typename V>
static inline bool Add_Node(HashTableClass<HashString, V> * table, HashString const & key, V const & value)
{
	DynamicVectorClass<HashObject<HashString, V> > & bucket = table->Buckets[table->HashFunction(key) % table->NumBuckets];
	bool found = false;
	for (int index = bucket.Count() - 1; index >= 0; index--) {
		if (bucket[index].Key == key) {
			found = true;
			break;
		}
	}
	if (found) {
		return(false);
	}
	return(bucket.Add(HashObject<HashString, V>(key, value)));
}

// FUNCTION: GAMEMD 0x006263D0
DynamicVectorClass<ColorScheme *> * __fastcall
ColorScheme::GeneratePalette(char const *name)
{
	SchemeLibrary *library = Library();
	DynamicVectorClass<ColorScheme *> *schemes = library->Lookup(name);
	if (schemes != NULL) {
		return schemes;
	}
	TheSchemeLibrary->Add(name);
	return TheSchemeLibrary->Lookup(name);
}

// FUNCTION: GAMEMD 0x00626660
int SchemeHash(char const * str)
{
	int hash = 0;
	while (*str) {
		hash = (*str++ + hash * 26) % 31;
	}
	return(hash);
}

// FUNCTION: GAMEMD 0x00626690
DynamicVectorClass<ColorScheme *> * __fastcall GetPaletteSchemesFromIterator(HashIterator * it)
{
	HashString * key = TheSchemeLibrary->Table->Next(it);
	if (key == NULL) {
		return(NULL);
	}
	SchemeNode ** node = TheSchemeLibrary->Table->Find(*key);
	if (node == NULL) {
		return(NULL);
	}
	SchemeNode * entry = *node;
	return(entry->Schemes);
}

// FUNCTION: GAMEMD 0x006267A0
void __fastcall Set_Scheme_Table_Theater(TheaterType theater)
{
	Library();
	if (TheSchemeLibrary->Mode != theater) {
		TheSchemeLibrary->Set_Mode(theater);
	}
}

// FUNCTION: GAMEMD 0x006269A0
void SchemeLibrary_Free(void)
{
	SchemeLibrary * library = Library();
	int count = library->Names->Count();
	for (int index = 0; index < count; index++) {
		delete (*TheSchemeLibrary->Names)[index];
	}
	TheSchemeLibrary->Names->Clear();
	TheSchemeLibrary->Colors->Clear();
}

// FUNCTION: GAMEMD 0x00626AB0
void __fastcall SchemeLibrary_Add(char const * name, HSVClass const & color)
{
	Library();
	char * copy = new char[256];
	strcpy(copy, name);
	TheSchemeLibrary->Names->Add(copy);
	TheSchemeLibrary->Colors->Add(color);
}


// FUNCTION: GAMEMD 0x00626C60
int __fastcall SchemeLibrary_Count(void)
{
	return(Library()->Names->Count());
}

class PaletteSchemeIterator
{
  public:
	PaletteSchemeIterator()
	{
		Position.BucketIndex = 0;
		Position.InBucketIndex = 0;
		Position.OutOfBuckets = false;
	}

	DynamicVectorClass<ColorScheme *> *Next()
	{
		HashString *key = TheSchemeLibrary->Table->Next(&Position);
		if (key == NULL)
			return NULL;

		SchemeNode **node = TheSchemeLibrary->Table->Find(*key);
		if (node == NULL)
			return NULL;

		SchemeNode *entry = *node;
		return entry->Schemes;
	}

	HashIterator Position;
};

// FUNCTION: GAMEMD 0x00626DA0
int __fastcall Palette_Scheme_Count(void)
{
	Library();
	PaletteSchemeIterator it;
	int count = 0;
	DynamicVectorClass<ColorScheme *> *schemes = it.Next();

	while (schemes != NULL) {
		count++;
		schemes = it.Next();
	}

	return count;
}

// FUNCTION: GAMEMD 0x00626FF0
void SchemeLibrary_Destroy(void)
{
	if (TheSchemeLibrary != NULL) {
		delete TheSchemeLibrary;
		TheSchemeLibrary = NULL;
	}
}

// FUNCTION: GAMEMD 0x00627020
void SchemeLibrary_Create(void)
{
	Library();
}

// FUNCTION: GAMEMD 0x00627170
SchemeLibrary::SchemeLibrary(void) :
	Mode(-1),
	Names(new DynamicVectorClass<char *>),
	Colors(new DynamicVectorClass<HSVClass>),
	Table(new HashTableClass<HashString, SchemeNode *>(10, 31, (int (__fastcall *)(HashString const &))SchemeHash))
{
}

// FUNCTION: GAMEMD 0x006272A0
SchemeLibrary::~SchemeLibrary(void)
{
	if (Table != NULL) {
		SchemeLibrary_Free();
		delete Names;
		delete Colors;

		PaletteSchemeIterator it;
		HashString * key = Table->Next(&it.Position);
		while (key != NULL) {
			SchemeNode ** node = Table->Find(*key);
			delete *node;
			key = Table->Next(&it.Position);
		}
		Table->Clear();
		delete Table;
	}
}

// FUNCTION: GAMEMD 0x006274F0
DynamicVectorClass<ColorScheme *> * SchemeLibrary::Lookup(char const * name)
{
	HashString key(name);
	SchemeNode ** node = Table->Find(key);
	if (node == NULL) {
		return(NULL);
	}
	return((*node)->Schemes);
}

// FUNCTION: GAMEMD 0x00627590
DynamicVectorClass<ColorScheme *> * SchemeLibrary::Generate(char const * name)
{
	if (Mode == -1) {
		return(NULL);
	}

	char path[256];
	strcpy(path, name);
	strcat(path, Theaters[Mode].Suffix);
	strcat(path, ".");
	strcat(path, PaletteExtension);
	strupr(path);

	PaletteClass pal;
	void const * file = FileSystem::LoadFile(path, false);
	if (file == NULL) {
		return(NULL);
	}
	memcpy(&pal, file, sizeof(pal));

	for (int slot = 0; slot < ARRAY_SIZE(pal); slot++) {
		RGBClass & entry = pal[slot];
		RGBClass color = entry;
		entry.Set_Red(color.Get_Red() << 2);
		entry.Set_Green(color.Get_Green() << 2);
		entry.Set_Blue(color.Get_Blue() << 2);
	}

	int count = Colors->Count();
	DynamicVectorClass<ColorScheme *> * schemes = new DynamicVectorClass<ColorScheme *>(20);
	for (int index = 0; index < count; index++) {
		char * id = (*Names)[index];
		HSVClass base = (*Colors)[index];
		ColorScheme * scheme = new ColorScheme(id, base, pal, GamePalette, 1, false);
		scheme->ID = index * 2;
		schemes->Add(scheme);
		scheme = new ColorScheme(id, base, pal, GamePalette, DRAWER_INTENSITY_LEVELS, false);
		scheme->ID = index * 2 + 1;
		schemes->Add(scheme);
	}
	return(schemes);
}

// FUNCTION: GAMEMD 0x006278C0
void SchemeLibrary::Add(char const *name)
{
	DynamicVectorClass<ColorScheme *> *schemes = Generate(name);
	SchemeNode *node = new SchemeNode(name, schemes);
	Add_Node(Table, name, node);
}

// FUNCTION: GAMEMD 0x00627A10
void SchemeLibrary::Replace(char const * name)
{
	HashString key(name);
	SchemeNode ** node = Table->Find(key);
	SchemeNode * entry = *node;
	entry->Replace(Generate(name));
}

// FUNCTION: GAMEMD 0x00627B20
void SchemeLibrary::Set_Mode(int mode)
{
	Mode = mode;
	PaletteSchemeIterator it;
	HashString * key = Table->Next(&it.Position);
	while (key != NULL) {
		Replace(key->Str);
		key = Table->Next(&it.Position);
	}
}

// TEMPLATE: GAMEMD 0x00627D20
// ?Clear@?$DynamicVectorClass@PAVColorScheme@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x00627D50
// ?ID@?$DynamicVectorClass@PAVColorScheme@@@@UAEHPBQAVColorScheme@@@Z
// TEMPLATE: GAMEMD 0x00627D70
// ?GetItem@?$VectorClass@PAVColorScheme@@@@UBEPAVColorScheme@@H@Z

// TEMPLATE: GAMEMD 0x00627D80
// ?Clear@?$DynamicVectorClass@VHSVClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x00627DB0
// ?ID@?$DynamicVectorClass@VHSVClass@@@@UAEHPBVHSVClass@@@Z
// TEMPLATE: GAMEMD 0x00627DE0
// ?GetItem@?$VectorClass@VHSVClass@@@@UBE?AVHSVClass@@H@Z

// TEMPLATE: GAMEMD 0x00627E10
// ??8?$VectorClass@PAVColorScheme@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x00627E50
// ?Resize@?$VectorClass@PAVColorScheme@@@@UAE_NHPBQAVColorScheme@@@Z
// TEMPLATE: GAMEMD 0x00627F00
// ?Clear@?$VectorClass@PAVColorScheme@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x00627F30
// ?ID@?$VectorClass@PAVColorScheme@@@@UAEHABQAVColorScheme@@@Z
// TEMPLATE: GAMEMD 0x00627F70
// ?ID@?$VectorClass@PAVColorScheme@@@@UAEHPBQAVColorScheme@@@Z
// TEMPLATE: GAMEMD 0x00627F90
// ?Resize@?$DynamicVectorClass@PAVColorScheme@@@@UAE_NHPBQAVColorScheme@@@Z
// TEMPLATE: GAMEMD 0x00628040
// ?ID@?$DynamicVectorClass@PAVColorScheme@@@@UAEHABQAVColorScheme@@@Z


// TEMPLATE: GAMEMD 0x00628070
// ??0?$HashTableClass@VHashString@@PAVSchemeNode@@@@QAE@HHP6IHABVHashString@@@Z@Z
// TEMPLATE: GAMEMD 0x00628110
// ?Find@?$HashTableClass@VHashString@@PAVSchemeNode@@@@QAEPAPAVSchemeNode@@ABVHashString@@@Z
// TEMPLATE: GAMEMD 0x00628170
// ?Next@?$HashTableClass@VHashString@@PAVSchemeNode@@@@QAEPAVHashString@@PAUHashIterator@@@Z




// TEMPLATE: GAMEMD 0x006281F0
// ??8?$VectorClass@VHSVClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x00628240
// ??0?$DynamicVectorClass@VHSVClass@@@@QAE@IPBVHSVClass@@@Z
// TEMPLATE: GAMEMD 0x006282E0
// ?Resize@?$VectorClass@VHSVClass@@@@UAE_NHPBVHSVClass@@@Z
// TEMPLATE: GAMEMD 0x006283E0
// ?Clear@?$VectorClass@VHSVClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x00628410
// ?ID@?$VectorClass@VHSVClass@@@@UAEHABVHSVClass@@@Z
// TEMPLATE: GAMEMD 0x00628470
// ?ID@?$VectorClass@VHSVClass@@@@UAEHPBVHSVClass@@@Z
// TEMPLATE: GAMEMD 0x006284A0
// ?Resize@?$DynamicVectorClass@VHSVClass@@@@UAE_NHPBVHSVClass@@@Z
// TEMPLATE: GAMEMD 0x006285A0
// ?ID@?$DynamicVectorClass@VHSVClass@@@@UAEHABVHSVClass@@@Z
// SYNTHETIC: GAMEMD 0x006285F0
// ??_G?$VectorClass@PAVColorScheme@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00628640
// ??_G?$DynamicVectorClass@PAVColorScheme@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00628690
// ??_E?$DynamicVectorClass@U?$HashObject@VHashString@@PAVSchemeNode@@@@@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x00628740
// ??_F?$DynamicVectorClass@U?$HashObject@VHashString@@PAVSchemeNode@@@@@@QAEXXZ

// SYNTHETIC: GAMEMD 0x00628760
// ??_G?$VectorClass@VHSVClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x006287B0
// ??_G?$DynamicVectorClass@VHSVClass@@@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x00628800
// ?Clear@?$DynamicVectorClass@U?$HashObject@VHashString@@PAVSchemeNode@@@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x00628830
// ?ID@?$DynamicVectorClass@U?$HashObject@VHashString@@PAVSchemeNode@@@@@@UAEHPBU?$HashObject@VHashString@@PAVSchemeNode@@@@@Z

// TEMPLATE: GAMEMD 0x00628860
// ?GetItem@?$VectorClass@U?$HashObject@VHashString@@PAVSchemeNode@@@@@@UBE?AU?$HashObject@VHashString@@PAVSchemeNode@@@@H@Z

// TEMPLATE: GAMEMD 0x006288A0
// ??8?$VectorClass@U?$HashObject@VHashString@@PAVSchemeNode@@@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x006288F0
// ?Resize@?$VectorClass@U?$HashObject@VHashString@@PAVSchemeNode@@@@@@UAE_NHPBU?$HashObject@VHashString@@PAVSchemeNode@@@@@Z

// TEMPLATE: GAMEMD 0x00628A40
// ?Clear@?$VectorClass@U?$HashObject@VHashString@@PAVSchemeNode@@@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x00628A70
// ?ID@?$VectorClass@U?$HashObject@VHashString@@PAVSchemeNode@@@@@@UAEHABU?$HashObject@VHashString@@PAVSchemeNode@@@@@Z

// TEMPLATE: GAMEMD 0x00628AD0
// ?ID@?$VectorClass@U?$HashObject@VHashString@@PAVSchemeNode@@@@@@UAEHPBU?$HashObject@VHashString@@PAVSchemeNode@@@@@Z

// TEMPLATE: GAMEMD 0x00628B00
// ??0?$DynamicVectorClass@U?$HashObject@VHashString@@PAVSchemeNode@@@@@@QAE@IPBU?$HashObject@VHashString@@PAVSchemeNode@@@@@Z

// TEMPLATE: GAMEMD 0x00628BB0
// ?Resize@?$DynamicVectorClass@U?$HashObject@VHashString@@PAVSchemeNode@@@@@@UAE_NHPBU?$HashObject@VHashString@@PAVSchemeNode@@@@@Z

// TEMPLATE: GAMEMD 0x00628D10
// ?Add@?$DynamicVectorClass@U?$HashObject@VHashString@@PAVSchemeNode@@@@@@QAE_NABU?$HashObject@VHashString@@PAVSchemeNode@@@@@Z

// TEMPLATE: GAMEMD 0x00628D80
// ?ID@?$DynamicVectorClass@U?$HashObject@VHashString@@PAVSchemeNode@@@@@@UAEHABU?$HashObject@VHashString@@PAVSchemeNode@@@@@Z

// TEMPLATE: GAMEMD 0x00628DD0
// ??0?$HashObject@VHashString@@PAVSchemeNode@@@@QAE@ABVHashString@@ABQAVSchemeNode@@@Z

// TEMPLATE: GAMEMD 0x00628DF0
// ??0?$VectorClass@VHSVClass@@@@QAE@HPBVHSVClass@@@Z


// SYNTHETIC: GAMEMD 0x00628E80
// ??_G?$VectorClass@U?$HashObject@VHashString@@PAVSchemeNode@@@@@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x00628ED0
// ??0?$VectorClass@U?$HashObject@VHashString@@PAVSchemeNode@@@@@@QAE@HPBU?$HashObject@VHashString@@PAVSchemeNode@@@@@Z
