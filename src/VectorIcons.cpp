#include "VectorIcons.h"

#include <Bitmap.h>
#include <Font.h>
#include <InterfaceDefs.h>
#include <Polygon.h>
#include <View.h>
#include <cstring>

BBitmap* VectorIcons::Create(VectorIconType type, float size)
{
	BRect bounds(0, 0, size - 1, size - 1);
	BBitmap* bitmap = new BBitmap(bounds, B_RGBA32, true);
	if (bitmap->InitCheck() != B_OK) {
		delete bitmap;
		return nullptr;
	}

	memset(bitmap->Bits(), 0, bitmap->BitsLength());

	BView* view = new BView(bounds, "icon_drawer", B_FOLLOW_ALL, 0);
	bitmap->Lock();
	bitmap->AddChild(view);
	view->SetFlags(view->Flags() | B_SUBPIXEL_PRECISE);

	float s = size;
	float m = s * 0.12f;
	float r = s - m;
	float mid = s * 0.5f;

	switch (type) {
		case VICON_NEW_NOTE: {
			// Cień kartki
			view->SetHighColor(make_color(0, 0, 0, 80));
			view->FillRoundRect(BRect(m + 3, m + 2, r - 2, r), 3.0f, 3.0f);
			// Kartka papieru z zagiętym rogiem
			float fold = s * 0.24f;
			BPoint pts[5] = {
				BPoint(m + 2, m), BPoint(r - 3 - fold, m),
				BPoint(r - 3, m + fold), BPoint(r - 3, r - 1), BPoint(m + 2, r - 1)
			};
			view->SetHighColor(make_color(235, 242, 250));
			view->FillPolygon(pts, 5);
			view->SetHighColor(make_color(90, 140, 200));
			view->SetPenSize(1.3f);
			view->StrokePolygon(pts, 5);
			// Zagięty róg
			BPoint corner[3] = {
				BPoint(r - 3 - fold, m), BPoint(r - 3, m + fold), BPoint(r - 3 - fold, m + fold)
			};
			view->SetHighColor(make_color(175, 200, 230));
			view->FillPolygon(corner, 3);
			// Linie tekstu na kartce
			view->SetHighColor(make_color(130, 155, 185));
			view->StrokeLine(BPoint(m + 5, m + fold + 3), BPoint(r - 7, m + fold + 3));
			view->StrokeLine(BPoint(m + 5, m + fold + 7), BPoint(mid + 1, m + fold + 7));
			// Zielone kółko z białym plusem w rogu
			float bRad = s * 0.21f;
			BPoint bc(r - bRad - 1, r - bRad - 1);
			view->SetHighColor(make_color(56, 161, 105));
			view->FillEllipse(bc, bRad, bRad);
			view->SetHighColor(make_color(255, 255, 255));
			view->SetPenSize(1.8f);
			float p = bRad * 0.55f;
			view->StrokeLine(BPoint(bc.x - p, bc.y), BPoint(bc.x + p, bc.y));
			view->StrokeLine(BPoint(bc.x, bc.y - p), BPoint(bc.x, bc.y + p));
			break;
		}
		case VICON_NEW_NOTEBOOK: {
			// Tylna okładka teczki z zakładką
			view->SetHighColor(make_color(214, 158, 46));
			view->FillRoundRect(BRect(m, m + 1, mid + 1, m + 7), 2.5f, 2.5f);
			view->FillRoundRect(BRect(m, m + 3, r, r - 2), 3.0f, 3.0f);
			// Biała kartka wystająca ze środka
			view->SetHighColor(make_color(245, 245, 245));
			view->FillRect(BRect(m + 3, m + 5, r - 3, m + 9));
			// Przednia złota klapa folderu
			view->SetHighColor(make_color(246, 211, 101));
			view->FillRoundRect(BRect(m, m + 7, r, r - 1), 3.0f, 3.0f);
			view->SetHighColor(make_color(183, 121, 31));
			view->SetPenSize(1.3f);
			view->StrokeRoundRect(BRect(m, m + 7, r, r - 1), 3.0f, 3.0f);
			break;
		}
		case VICON_DELETE: {
			float w = r - m;
			float lidY = m + w * 0.22f;
			// Rączka pokrywki
			view->SetHighColor(make_color(203, 213, 224));
			view->SetPenSize(1.4f);
			view->StrokeRoundRect(BRect(mid - w * 0.16f, m, mid + w * 0.16f, lidY + 1.0f), 1.0f, 1.0f);
			// Pokrywka
			view->SetHighColor(make_color(245, 101, 101));
			view->FillRoundRect(BRect(m + w * 0.08f, lidY, r - w * 0.08f, lidY + w * 0.13f), 1.0f, 1.0f);
			// Trapezowy korpus kosza
			BPoint body[4] = {
				BPoint(m + w * 0.16f, lidY + w * 0.18f),
				BPoint(r - w * 0.16f, lidY + w * 0.18f),
				BPoint(r - w * 0.22f, r),
				BPoint(m + w * 0.22f, r)
			};
			view->SetHighColor(make_color(229, 62, 62));
			view->FillPolygon(body, 4);
			view->SetHighColor(make_color(155, 44, 44));
			view->SetPenSize(1.1f);
			view->StrokePolygon(body, 4);
			// Dwa pionowe żeberka wewnątrz pojemnika
			view->SetHighColor(make_color(254, 215, 215));
			view->StrokeLine(BPoint(mid - w * 0.12f, lidY + w * 0.30f), BPoint(mid - w * 0.10f, r - w * 0.14f));
			view->StrokeLine(BPoint(mid + w * 0.12f, lidY + w * 0.30f), BPoint(mid + w * 0.10f, r - w * 0.14f));
			break;
		}
		case VICON_SEARCH: {
			float rad = s * 0.25f;
			BPoint c(mid - 2.5f, mid - 2.5f);
			// Rączka lupy
			view->SetHighColor(make_color(160, 174, 192));
			view->SetPenSize(3.2f);
			view->StrokeLine(BPoint(c.x + rad * 0.7f, c.y + rad * 0.7f), BPoint(r - 1.5f, r - 1.5f));
			// Szkło powiększające + błysk
			view->SetHighColor(make_color(129, 230, 217, 140));
			view->FillEllipse(c, rad, rad);
			view->SetHighColor(make_color(49, 151, 149));
			view->SetPenSize(2.0f);
			view->StrokeEllipse(c, rad, rad);
			view->SetHighColor(make_color(255, 255, 255, 200));
			view->SetPenSize(1.4f);
			view->StrokeArc(c, rad * 0.6f, rad * 0.6f, 110.0f, 70.0f);
			break;
		}
		case VICON_CLEAR: {
			view->SetHighColor(make_color(229, 62, 62));
			view->FillEllipse(BPoint(mid, mid), s * 0.34f, s * 0.34f);
			view->SetHighColor(make_color(255, 255, 255));
			view->SetPenSize(1.6f);
			float p = s * 0.16f;
			view->StrokeLine(BPoint(mid - p, mid - p), BPoint(mid + p, mid + p));
			view->StrokeLine(BPoint(mid + p, mid - p), BPoint(mid - p, mid + p));
			break;
		}
		case VICON_PANEL_NOTEBOOKS:
		case VICON_PANEL_NOTES:
		case VICON_SPLIT_VIEW:
		case VICON_PREVIEW_VIEW: {
			BRect box(m, m + 2, r, r - 2);
			float w = box.Width();
			float x1 = box.left + w * 0.26f;
			float x2 = box.left + w * 0.54f;

			// Tło okna (ciemny łupkowy)
			view->SetHighColor(make_color(45, 55, 72));
			view->FillRoundRect(box, 3.5f, 3.5f);

			// Podświetlenie aktywnego panelu w zależności od ikony
			if (type == VICON_PANEL_NOTEBOOKS) {
				view->SetHighColor(make_color(236, 201, 75)); // Złoty: 1. panel (Notatniki)
				view->FillRect(BRect(box.left + 1, box.top + 1, x1, box.bottom - 1));
			} else if (type == VICON_PANEL_NOTES) {
				view->SetHighColor(make_color(66, 153, 225)); // Niebieski: 2. panel (Lista/Szukaj)
				view->FillRect(BRect(x1, box.top + 1, x2, box.bottom - 1));
			} else {
				view->SetHighColor(make_color(159, 122, 234)); // Fioletowy: 3. panel (Edytor/Podgląd)
				view->FillRect(BRect(x2, box.top + 1, box.right - 1, box.bottom - 1));
			}

			// Ramka i pionowe linie podziału 3 kolumn
			view->SetHighColor(make_color(203, 213, 224));
			view->SetPenSize(1.5f);
			view->StrokeRoundRect(box, 3.5f, 3.5f);
			view->StrokeLine(BPoint(x1, box.top + 1), BPoint(x1, box.bottom - 1));
			view->StrokeLine(BPoint(x2, box.top + 1), BPoint(x2, box.bottom - 1));
			break;
		}
		case VICON_EDITOR_VIEW: {
			view->SetHighColor(make_color(66, 153, 225));
			view->SetPenSize(1.6f);
			view->StrokeRoundRect(BRect(m, m + 2, r, r - 2), 3.0f, 3.0f);
			view->StrokeLine(BPoint(m + 4, mid - 3), BPoint(r - 4, mid - 3));
			view->StrokeLine(BPoint(m + 4, mid + 3), BPoint(mid + 3, mid + 3));
			break;
		}
		case VICON_MD_BOLD: {
			BFont f(be_bold_font);
			f.SetSize(s * 0.74f);
			view->SetFont(&f);
			view->SetHighColor(make_color(246, 224, 94));
			view->DrawString("B", BPoint(s * 0.25f, s * 0.78f));
			break;
		}
		case VICON_MD_ITALIC: {
			BFont f(be_bold_font);
			f.SetFace(B_BOLD_FACE | B_ITALIC_FACE);
			f.SetSize(s * 0.74f);
			view->SetFont(&f);
			view->SetHighColor(make_color(129, 230, 217));
			view->DrawString("I", BPoint(s * 0.35f, s * 0.78f));
			break;
		}
		case VICON_MD_H1: {
			BFont f(be_bold_font);
			f.SetSize(s * 0.64f);
			view->SetFont(&f);
			view->SetHighColor(make_color(99, 179, 237));
			view->DrawString("H1", BPoint(s * 0.12f, s * 0.75f));
			break;
		}
		case VICON_MD_H2: {
			BFont f(be_bold_font);
			f.SetSize(s * 0.62f);
			view->SetFont(&f);
			view->SetHighColor(make_color(99, 179, 237));
			view->DrawString("H2", BPoint(s * 0.12f, s * 0.75f));
			break;
		}
		case VICON_MD_H3: {
			BFont f(be_bold_font);
			f.SetSize(s * 0.62f);
			view->SetFont(&f);
			view->SetHighColor(make_color(99, 179, 237));
			view->DrawString("H3", BPoint(s * 0.12f, s * 0.75f));
			break;
		}
		case VICON_MD_STRIKE: {
			BFont f(be_bold_font);
			f.SetSize(s * 0.70f);
			view->SetFont(&f);
			view->SetHighColor(make_color(245, 101, 101));
			view->DrawString("S", BPoint(s * 0.28f, s * 0.77f));
			view->SetPenSize(1.8f);
			view->StrokeLine(BPoint(m + 1, mid), BPoint(r - 1, mid));
			break;
		}
		case VICON_MD_CODEBLOCK: {
			view->SetHighColor(make_color(104, 211, 145));
			view->SetPenSize(1.5f);
			view->StrokeRoundRect(BRect(m, m + 1, r, r - 1), 2.5f, 2.5f);
			view->StrokeLine(BPoint(m + 4, mid - 2.5f), BPoint(r - 5, mid - 2.5f));
			view->StrokeLine(BPoint(m + 4, mid + 2.5f), BPoint(mid + 2, mid + 2.5f));
			break;
		}
		case VICON_MD_TASK: {
			view->SetHighColor(make_color(72, 187, 120));
			view->SetPenSize(1.6f);
			view->StrokeRoundRect(BRect(m + 1, m + 1, r - 1, r - 1), 2.5f, 2.5f);
			view->StrokeLine(BPoint(m + 4, mid), BPoint(mid - 0.5f, r - 4));
			view->StrokeLine(BPoint(mid - 0.5f, r - 4), BPoint(r - 3.5f, m + 4));
			break;
		}
		case VICON_MD_WIKILINK: {
			BFont f(be_bold_font);
			f.SetSize(s * 0.56f);
			view->SetFont(&f);
			view->SetHighColor(make_color(79, 209, 197));
			view->DrawString("[[]]", BPoint(s * 0.08f, s * 0.74f));
			break;
		}
		case VICON_MD_LINK: {
			view->SetHighColor(make_color(79, 209, 197));
			view->SetPenSize(1.8f);
			view->StrokeRoundRect(BRect(m, mid - 3.5f, mid + 2, mid + 3.5f), 3.0f, 3.0f);
			view->StrokeRoundRect(BRect(mid - 2, mid - 3.5f, r, mid + 3.5f), 3.0f, 3.0f);
			break;
		}
		case VICON_MD_TABLE: {
			view->SetHighColor(make_color(79, 209, 197));
			view->SetPenSize(1.5f);
			view->StrokeRoundRect(BRect(m, m + 1, r, r - 1), 2.0f, 2.0f);
			view->StrokeLine(BPoint(m, m + 6), BPoint(r, m + 6));
			view->StrokeLine(BPoint(m, mid + 2), BPoint(r, mid + 2));
			view->StrokeLine(BPoint(mid, m + 1), BPoint(mid, r - 1));
			break;
		}
		case VICON_MD_HR: {
			view->SetHighColor(make_color(160, 174, 192));
			view->SetPenSize(2.2f);
			view->StrokeLine(BPoint(m, mid), BPoint(r, mid));
			break;
		}
		case VICON_MD_CODE: {
			view->SetHighColor(make_color(104, 211, 145));
			view->SetPenSize(1.8f);
			view->StrokeLine(BPoint(mid - 2, m + 2), BPoint(m + 1, mid));
			view->StrokeLine(BPoint(m + 1, mid), BPoint(mid - 2, r - 2));
			view->StrokeLine(BPoint(mid + 2, m + 2), BPoint(r - 1, mid));
			view->StrokeLine(BPoint(r - 1, mid), BPoint(mid + 2, r - 2));
			break;
		}
		case VICON_MD_NUMLIST: {
			BFont f(be_bold_font);
			f.SetSize(s * 0.46f);
			view->SetFont(&f);
			view->SetHighColor(make_color(183, 148, 244));
			view->DrawString("1.", BPoint(m, m + 6));
			view->DrawString("2.", BPoint(m, r - 1));
			view->SetPenSize(1.6f);
			view->StrokeLine(BPoint(mid + 1, m + 3.5f), BPoint(r, m + 3.5f));
			view->StrokeLine(BPoint(mid + 1, r - 3.5f), BPoint(r, r - 3.5f));
			break;
		}
		case VICON_MD_IMAGE: {
			view->SetHighColor(make_color(72, 187, 120));
			view->SetPenSize(1.6f);
			view->StrokeRoundRect(BRect(m, m + 1, r, r - 1), 2.5f, 2.5f);
			view->SetHighColor(make_color(236, 201, 75));
			view->FillEllipse(BPoint(m + 4.5f, m + 5.5f), 1.8f, 1.8f);
			view->SetHighColor(make_color(72, 187, 120));
			view->StrokeLine(BPoint(m + 2, r - 3), BPoint(mid - 1, mid));
			view->StrokeLine(BPoint(mid - 1, mid), BPoint(mid + 2, r - 4));
			view->StrokeLine(BPoint(mid + 2, r - 4), BPoint(r - 3, mid - 1));
			break;
		}
		case VICON_MD_HIGHLIGHT: {
			view->SetHighColor(make_color(236, 201, 75, 110));
			view->FillRoundRect(BRect(m, m + 2, r, r - 2), 2.5f, 2.5f);
			BFont f(be_bold_font);
			f.SetSize(s * 0.62f);
			view->SetFont(&f);
			view->SetHighColor(make_color(236, 201, 75));
			view->DrawString("H", BPoint(s * 0.27f, s * 0.74f));
			break;
		}
		case VICON_MD_LIST: {
			view->SetHighColor(make_color(183, 148, 244));
			view->SetPenSize(1.7f);
			for (int i = 0; i < 3; ++i) {
				float y = m + 3 + i * (s * 0.26f);
				view->FillEllipse(BPoint(m + 2, y), 1.8f, 1.8f);
				view->StrokeLine(BPoint(m + 7, y), BPoint(r - 1, y));
			}
			break;
		}
		case VICON_MD_QUOTE: {
			view->SetHighColor(make_color(246, 224, 94));
			view->FillRect(BRect(m + 2, m + 2, m + 5, r - 2));
			view->SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
			view->SetPenSize(1.5f);
			view->StrokeLine(BPoint(m + 9, m + 4), BPoint(r - 2, m + 4));
			view->StrokeLine(BPoint(m + 9, mid), BPoint(r - 4, mid));
			view->StrokeLine(BPoint(m + 9, r - 4), BPoint(r - 2, r - 4));
			break;
		}
		case VICON_QUIT: {
			view->SetHighColor(make_color(245, 101, 101));
			view->SetPenSize(1.8f);
			view->StrokeArc(BPoint(mid, mid), s * 0.30f, s * 0.30f, 125.0f, 290.0f);
			view->StrokeLine(BPoint(mid, m), BPoint(mid, mid));
			break;
		}
		case VICON_EXPORT: {
			view->SetHighColor(make_color(66, 153, 225));
			view->SetPenSize(1.6f);
			view->StrokeRoundRect(BRect(m + 2, m + 2, r - 2, r), 2.5f, 2.5f);
			view->SetHighColor(make_color(72, 187, 120));
			view->SetPenSize(1.8f);
			view->StrokeLine(BPoint(mid, mid + 2), BPoint(mid, m));
			view->StrokeLine(BPoint(mid - 3.5f, m + 3.5f), BPoint(mid, m));
			view->StrokeLine(BPoint(mid + 3.5f, m + 3.5f), BPoint(mid, m));
			break;
		}
		case VICON_IMPORT: {
			view->SetHighColor(make_color(66, 153, 225));
			view->SetPenSize(1.6f);
			view->StrokeRoundRect(BRect(m + 2, m + 2, r - 2, r), 2.5f, 2.5f);
			view->SetHighColor(make_color(236, 201, 75));
			view->SetPenSize(1.8f);
			view->StrokeLine(BPoint(mid, m), BPoint(mid, mid + 2));
			view->StrokeLine(BPoint(mid - 3.5f, mid - 1.5f), BPoint(mid, mid + 2));
			view->StrokeLine(BPoint(mid + 3.5f, mid - 1.5f), BPoint(mid, mid + 2));
			break;
		}
		case VICON_UNDO: {
			view->SetHighColor(make_color(99, 179, 237));
			view->SetPenSize(1.8f);
			view->StrokeLine(BPoint(m + 1, mid - 1), BPoint(m + 5, mid - 5));
			view->StrokeLine(BPoint(m + 1, mid - 1), BPoint(m + 5, mid + 3));
			view->StrokeArc(BPoint(mid + 1, mid + 2), s * 0.28f, s * 0.25f, 0.0f, 150.0f);
			break;
		}
		case VICON_REDO: {
			view->SetHighColor(make_color(72, 187, 120));
			view->SetPenSize(1.8f);
			view->StrokeLine(BPoint(r - 1, mid - 1), BPoint(r - 5, mid - 5));
			view->StrokeLine(BPoint(r - 1, mid - 1), BPoint(r - 5, mid + 3));
			view->StrokeArc(BPoint(mid - 1, mid + 2), s * 0.28f, s * 0.25f, 30.0f, 150.0f);
			break;
		}
		case VICON_SETTINGS: {
			view->SetHighColor(make_color(113, 128, 150));
			view->SetPenSize(2.2f);
			view->StrokeEllipse(BPoint(mid, mid), s * 0.25f, s * 0.25f);
			view->SetHighColor(make_color(236, 201, 75));
			view->FillEllipse(BPoint(mid, mid), s * 0.11f, s * 0.11f);
			view->SetHighColor(make_color(160, 174, 192));
			view->SetPenSize(2.0f);
			view->StrokeLine(BPoint(mid, m), BPoint(mid, m + 3.5f));
			view->StrokeLine(BPoint(mid, r - 3.5f), BPoint(mid, r));
			view->StrokeLine(BPoint(m, mid), BPoint(m + 3.5f, mid));
			view->StrokeLine(BPoint(r - 3.5f, mid), BPoint(r, mid));
			view->StrokeLine(BPoint(m + 2.5f, m + 2.5f), BPoint(m + 5, m + 5));
			view->StrokeLine(BPoint(r - 5, r - 5), BPoint(r - 2.5f, r - 2.5f));
			view->StrokeLine(BPoint(r - 2.5f, m + 2.5f), BPoint(r - 5, m + 5));
			view->StrokeLine(BPoint(m + 5, r - 5), BPoint(m + 2.5f, r - 2.5f));
			break;
		}
		case VICON_LANG: {
			float rad = s * 0.36f;
			BPoint c(mid, mid);
			view->SetHighColor(make_color(49, 130, 206));
			view->FillEllipse(c, rad, rad);
			view->SetHighColor(make_color(104, 211, 145));
			view->FillEllipse(BPoint(mid - 1.5f, mid - 1.0f), rad * 0.45f, rad * 0.55f);
			view->SetHighColor(make_color(190, 227, 248));
			view->SetPenSize(1.1f);
			view->StrokeEllipse(c, rad, rad);
			view->StrokeEllipse(c, rad * 0.45f, rad);
			view->StrokeLine(BPoint(c.x - rad, c.y), BPoint(c.x + rad, c.y));
			break;
		}
		case VICON_FLAG_PL: {
			BRect flag(m, m + 2, r, r - 2);
			view->SetHighColor(make_color(250, 250, 250));
			view->FillRect(BRect(flag.left, flag.top, flag.right, mid));
			view->SetHighColor(make_color(220, 38, 38));
			view->FillRect(BRect(flag.left, mid, flag.right, flag.bottom));
			view->SetHighColor(make_color(160, 174, 192));
			view->SetPenSize(1.0f);
			view->StrokeRect(flag);
			break;
		}
		case VICON_FLAG_EN: {
			BRect flag(m, m + 2, r, r - 2);
			view->SetHighColor(make_color(30, 58, 138));
			view->FillRect(flag);
			// Białe pasy krzyża
			view->SetHighColor(make_color(255, 255, 255));
			view->SetPenSize(2.6f);
			view->StrokeLine(BPoint(flag.left, mid), BPoint(flag.right, mid));
			view->StrokeLine(BPoint(mid, flag.top), BPoint(mid, flag.bottom));
			// Czerwony krzyż św. Jerzego
			view->SetHighColor(make_color(220, 38, 38));
			view->SetPenSize(1.5f);
			view->StrokeLine(BPoint(flag.left, mid), BPoint(flag.right, mid));
			view->StrokeLine(BPoint(mid, flag.top), BPoint(mid, flag.bottom));
			view->SetHighColor(make_color(160, 174, 192));
			view->SetPenSize(1.0f);
			view->StrokeRect(flag);
			break;
		}
		case VICON_PIN: {
			view->SetHighColor(make_color(236, 201, 75));
			view->FillRoundRect(BRect(m + 3, m, r - 3, m + 3), 1.5f, 1.5f);
			view->FillRect(BRect(m + 4.5f, m + 3, r - 4.5f, mid + 1));
			view->FillRoundRect(BRect(m + 2, mid + 1, r - 2, mid + 3.5f), 1.5f, 1.5f);
			view->SetHighColor(make_color(203, 213, 224));
			view->SetPenSize(1.6f);
			view->StrokeLine(BPoint(mid, mid + 3.5f), BPoint(mid, r));
			break;
		}
		case VICON_DUPLICATE: {
			view->SetHighColor(make_color(99, 179, 237));
			view->SetPenSize(1.5f);
			view->StrokeRoundRect(BRect(m + 3, m, r, r - 3), 2.0f, 2.0f);
			view->SetHighColor(make_color(129, 230, 217));
			view->StrokeRoundRect(BRect(m, m + 3, r - 3, r), 2.0f, 2.0f);
			break;
		}
		case VICON_CUT: {
			view->SetHighColor(make_color(246, 173, 85));
			view->SetPenSize(1.5f);
			view->StrokeEllipse(BPoint(m + 2.5f, r - 2.5f), 2.3f, 2.3f);
			view->StrokeEllipse(BPoint(r - 2.5f, r - 2.5f), 2.3f, 2.3f);
			view->SetHighColor(make_color(203, 213, 224));
			view->StrokeLine(BPoint(m + 4.0f, r - 4.0f), BPoint(r - 2.0f, m));
			view->StrokeLine(BPoint(r - 4.0f, r - 4.0f), BPoint(m + 2.0f, m));
			break;
		}
		case VICON_COPY: {
			view->SetHighColor(make_color(99, 179, 237));
			view->SetPenSize(1.4f);
			view->StrokeRoundRect(BRect(m + 3, m, r, r - 3), 1.5f, 1.5f);
			view->SetHighColor(make_color(190, 227, 248));
			view->FillRoundRect(BRect(m, m + 3, r - 3, r), 1.5f, 1.5f);
			view->SetHighColor(make_color(49, 130, 206));
			view->StrokeRoundRect(BRect(m, m + 3, r - 3, r), 1.5f, 1.5f);
			break;
		}
		case VICON_PASTE: {
			view->SetHighColor(make_color(214, 158, 46));
			view->FillRoundRect(BRect(m + 1, m + 2, r - 1, r), 2.0f, 2.0f);
			view->SetHighColor(make_color(247, 250, 252));
			view->FillRect(BRect(m + 3, m + 4, r - 3, r - 2));
			view->SetHighColor(make_color(160, 174, 192));
			view->FillRoundRect(BRect(mid - 2.5f, m, mid + 2.5f, m + 3), 1.0f, 1.0f);
			break;
		}
		case VICON_SELECT_ALL: {
			view->SetHighColor(make_color(79, 209, 197));
			view->SetPenSize(1.4f);
			view->StrokeRect(BRect(m, m, r, r));
			view->FillRect(BRect(m + 2.5f, m + 2.5f, r - 2.5f, m + 4.5f));
			view->FillRect(BRect(m + 2.5f, mid - 1.0f, r - 2.5f, mid + 1.0f));
			view->FillRect(BRect(m + 2.5f, r - 4.5f, r - 2.5f, r - 2.5f));
			break;
		}
		case VICON_SPELL_CHECK: {
			view->SetHighColor(make_color(72, 187, 120));
			view->SetPenSize(1.8f);
			view->StrokeLine(BPoint(m, mid + 1), BPoint(mid - 1, r - 1));
			view->StrokeLine(BPoint(mid - 1, r - 1), BPoint(r, m + 1));
			break;
		}
		case VICON_PRINT: {
			view->SetHighColor(make_color(160, 174, 192));
			view->FillRoundRect(BRect(m, mid - 2, r, r - 2), 1.5f, 1.5f);
			view->SetHighColor(make_color(247, 250, 252));
			view->FillRect(BRect(m + 2.5f, m, r - 2.5f, mid - 1));
			view->FillRect(BRect(m + 2.5f, mid + 1, r - 2.5f, r));
			view->SetHighColor(make_color(72, 187, 120));
			view->FillEllipse(BPoint(r - 2.5f, mid), 1.1f, 1.1f);
			break;
		}
		case VICON_OUTLINE: {
			view->SetHighColor(make_color(99, 179, 237));
			view->FillRect(BRect(m, m + 1, r, m + 3));
			view->SetHighColor(make_color(79, 209, 197));
			view->FillRect(BRect(m + 2.5f, mid - 1, r, mid + 1));
			view->FillRect(BRect(m + 4.5f, r - 3, r, r - 1));
			break;
		}
		case VICON_DROPDOWN: {
			BPoint tri[3] = {
				BPoint(mid - 3.5f, mid - 1.5f),
				BPoint(mid + 3.5f, mid - 1.5f),
				BPoint(mid, mid + 3.0f)
			};
			view->SetHighColor(make_color(203, 213, 224));
			view->FillPolygon(tri, 3);
			break;
		}
		case VICON_INFO: {
			view->SetHighColor(make_color(66, 153, 225));
			view->FillEllipse(BPoint(mid, mid), s * 0.34f, s * 0.34f);
			view->SetHighColor(make_color(255, 255, 255));
			view->SetPenSize(1.7f);
			view->StrokeLine(BPoint(mid, mid - 1), BPoint(mid, mid + 4));
			view->FillEllipse(BPoint(mid, mid - 4), 1.2f, 1.2f);
			break;
		}
	}

	view->Sync();
	bitmap->RemoveChild(view);
	delete view;
	bitmap->Unlock();
	return bitmap;
}
