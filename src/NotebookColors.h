#ifndef NOTEBOOK_COLORS_H
#define NOTEBOOK_COLORS_H

#include <InterfaceDefs.h>
#include <cstdint>

inline rgb_color GetNotebookColor(int64_t notebookId)
{
	static const rgb_color kPalette[] = {
		{  66, 153, 225, 255 }, // Niebieski
		{  72, 187, 120, 255 }, // Zielony
		{ 236, 201,  75, 255 }, // Złoty / Bursztynowy
		{ 159, 122, 234, 255 }, // Fioletowy
		{ 237, 137,  54, 255 }, // Pomarańczowy
		{  56, 178, 172, 255 }, // Turkusowy
		{ 245, 101, 101, 255 }, // Koralowy / Czerwony
		{ 237, 100, 166, 255 }  // Różowy / Magenta
	};

	if (notebookId == -1)
		return make_color(229, 62, 62);
	if (notebookId <= 0)
		return make_color(160, 174, 192);

	int32 idx = static_cast<int32>((notebookId - 1) % 8);
	if (idx < 0)
		idx += 8;
	return kPalette[idx];
}

#endif // NOTEBOOK_COLORS_H
