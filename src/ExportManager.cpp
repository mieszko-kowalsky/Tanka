#include "ExportManager.h"

#include <AppFileInfo.h>
#include <Application.h>
#include <Directory.h>
#include <Path.h>
#include <hpdf.h>
#include <NodeInfo.h>
#include <Roster.h>
#include <sstream>
#include <File.h>
#include <Path.h>
#include <String.h>

static BString SanitizeName(const std::string& raw, const char* fallback)
{
	BString name(raw.empty() ? "" : raw.c_str());
	name.Trim();
	if (name.IsEmpty())
		name = fallback;

	name.ReplaceAll("/", "_");
	name.ReplaceAll(":", "_");
	name.ReplaceAll("\n", " ");
	return name;
}

static int32 ExportSingleNotebook(DatabaseManager& db, int64_t nbId, const BPath& parentDir)
{
	BPath nbDir(parentDir);
	BString folderName = SanitizeName(db.GetNotebookName(nbId), "Notatnik");
	nbDir.Append(folderName.String());
	create_directory(nbDir.Path(), 0755);

	auto notes = db.SearchNotes(nbId, "");
	int32 exported = 0;

	for (const auto& summary : notes) {
		NoteData data;
		if (!db.GetNote(summary.id, data))
			continue;

		BString fallback;
		fallback.SetToFormat("Notatka_%lld", (long long)data.id);
		BString fileName = SanitizeName(data.title, fallback.String());
		fileName << ".md";

		BPath filePath(nbDir);
		filePath.Append(fileName.String());

		BString content;
		content << "# " << data.title.c_str() << "\n\n" << data.body.c_str() << "\n";

		BFile file(filePath.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
		if (file.InitCheck() == B_OK) {
			file.Write(content.String(), content.Length());
			++exported;
		}
	}

	return exported;
}

int32 ExportManager::ExportNotebookToDir(DatabaseManager& db, int64_t notebookId,
	const entry_ref& dirRef)
{
	BPath baseDir(&dirRef);
	if (baseDir.InitCheck() != B_OK)
		return 0;

	if (notebookId > 0)
		return ExportSingleNotebook(db, notebookId, baseDir);

	// Dla widoku "Wszystkie notatki" tworzymy katalog Tanka_Eksport z podfolderami dla każdego notatnika
	baseDir.Append("Tanka_Eksport");
	create_directory(baseDir.Path(), 0755);

	int32 totalExported = 0;
	for (const auto& nb : db.GetNotebooks())
		totalExported += ExportSingleNotebook(db, nb.id, baseDir);

	return totalExported;
}

#include <Message.h>

int32 ExportManager::ExportToTankaFile(DatabaseManager& db, int64_t notebookId,
	const entry_ref& dirRef, const char* fileName)
{
	BPath filePath(&dirRef);
	if (filePath.InitCheck() != B_OK)
		return 0;

	BString name(fileName ? fileName : "kopia.tka");
	if (!name.EndsWith(".tka"))
		name << ".tka";
	filePath.Append(name.String());

	BMessage archive('tkbk');
	archive.AddString("format", "TANKA_BACKUP_V1");

	auto notes = db.SearchNotes(notebookId, "");
	int32 count = 0;

	for (const auto& summary : notes) {
		NoteData data;
		if (!db.GetNote(summary.id, data))
			continue;

		std::string nbName = db.GetNotebookName(data.notebookId);
		BMessage noteMsg('tkn0');
		noteMsg.AddString("notebook", nbName.c_str());
		noteMsg.AddString("title", data.title.c_str());
		noteMsg.AddString("body", data.body.c_str());

		archive.AddMessage("note", &noteMsg);
		++count;
	}

	BFile file(filePath.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (file.InitCheck() != B_OK || archive.Flatten(&file) != B_OK)
		return -1;

	BNodeInfo nInfo(&file);
	nInfo.SetType("application/x-vnd.Tanka-archive");
	app_info aInfo;
	if (be_app != nullptr && be_app->GetAppInfo(&aInfo) == B_OK) {
		BFile appFile(&aInfo.ref, B_READ_ONLY);
		BAppFileInfo appInfo(&appFile);
		uint8* iconData = nullptr;
		size_t iconSize = 0;
		if (appInfo.GetIcon(&iconData, &iconSize) == B_OK && iconData != nullptr) {
			file.WriteAttr("BEOS:ICON", B_VECTOR_ICON_TYPE, 0, iconData, iconSize);
			free(iconData);
		}
	}

	return count;
}

int32 ExportManager::ImportFromTankaFile(DatabaseManager& db, const entry_ref& fileRef)
{
	BFile file(&fileRef, B_READ_ONLY);
	if (file.InitCheck() != B_OK)
		return -1;

	BMessage archive;
	if (archive.Unflatten(&file) != B_OK)
		return -1;

	const char* fmt = nullptr;
	if (archive.FindString("format", &fmt) != B_OK || BString(fmt) != "TANKA_BACKUP_V1")
		return -1;

	int32 imported = 0;
	BMessage noteMsg;
	for (int32 i = 0; archive.FindMessage("note", i, &noteMsg) == B_OK; ++i) {
		const char* nbName = nullptr;
		const char* title = nullptr;
		const char* body = nullptr;

		noteMsg.FindString("notebook", &nbName);
		noteMsg.FindString("title", &title);
		noteMsg.FindString("body", &body);

		int64_t nbId = (nbName && nbName[0]) ? db.GetOrCreateNotebook(nbName) : 1;
		if (db.CreateNote(nbId, title ? title : "Zaimportowana notatka", body ? body : "") > 0)
			++imported;
	}

	return imported;
}

bool ExportManager::ExportNoteToFile(DatabaseManager& db, int64_t noteId,
	const entry_ref& dirRef, const char* fileName)
{
	NoteData data;
	if (!db.GetNote(noteId, data))
		return false;

	BPath filePath(&dirRef);
	if (filePath.InitCheck() != B_OK)
		return false;

	BString name(fileName ? fileName : "note.md");
	if (!name.IEndsWith(".md"))
		name << ".md";
	filePath.Append(name.String());

	BString content;
	content << "# " << data.title.c_str() << "\n\n" << data.body.c_str() << "\n";

	BFile file(filePath.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (file.InitCheck() != B_OK)
		return false;

	file.Write(content.String(), content.Length());
	return true;
}


static std::string EscapeHtml(const std::string& s)
{
	std::string out;
	out.reserve(s.size());
	for (char c : s) {
		if (c == '&') out += "&amp;";
		else if (c == '<') out += "&lt;";
		else if (c == '>') out += "&gt;";
		else if (c == '"') out += "&quot;";
		else out.push_back(c);
	}
	return out;
}

static std::string FormatInlineHtml(const std::string& line)
{
	std::string out;
	size_t i = 0;
	while (i < line.size()) {
		if (i + 1 < line.size() && line[i] == '!' && line[i + 1] == '[') {
			size_t cb = line.find(']', i + 2);
			if (cb != std::string::npos && cb + 1 < line.size() && line[cb + 1] == '(') {
				size_t cp = line.find(')', cb + 2);
				if (cp != std::string::npos) {
					std::string alt = line.substr(i + 2, cb - (i + 2));
					std::string src = line.substr(cb + 2, cp - (cb + 2));
					out += "<img src=\"" + EscapeHtml(src) + "\" alt=\"" + EscapeHtml(alt) + "\">";
					i = cp + 1;
					continue;
				}
			}
		}
		if (line[i] == '`') {
			size_t end = line.find('`', i + 1);
			if (end != std::string::npos) {
				out += "<code>" + EscapeHtml(line.substr(i + 1, end - (i + 1))) + "</code>";
				i = end + 1;
				continue;
			}
		}
		if (i + 1 < line.size() && line[i] == '*' && line[i + 1] == '*') {
			size_t end = line.find("**", i + 2);
			if (end != std::string::npos) {
				out += "<strong>" + FormatInlineHtml(line.substr(i + 2, end - (i + 2))) + "</strong>";
				i = end + 2;
				continue;
			}
		}
		if (i + 1 < line.size() && line[i] == '~' && line[i + 1] == '~') {
			size_t end = line.find("~~", i + 2);
			if (end != std::string::npos) {
				out += "<del>" + FormatInlineHtml(line.substr(i + 2, end - (i + 2))) + "</del>";
				i = end + 2;
				continue;
			}
		}
		if (i + 1 < line.size() && line[i] == '=' && line[i + 1] == '=') {
			size_t end = line.find("==", i + 2);
			if (end != std::string::npos) {
				out += "<mark>" + FormatInlineHtml(line.substr(i + 2, end - (i + 2))) + "</mark>";
				i = end + 2;
				continue;
			}
		}
		if (i + 1 < line.size() && line[i] == '[' && line[i + 1] == '[') {
			size_t end = line.find("]]", i + 2);
			if (end != std::string::npos) {
				out += "<strong><u>" + EscapeHtml(line.substr(i + 2, end - (i + 2))) + "</u></strong>";
				i = end + 2;
				continue;
			}
		}
		if (line[i] == '[') {
			size_t cb = line.find(']', i + 1);
			if (cb != std::string::npos && cb + 1 < line.size() && line[cb + 1] == '(') {
				size_t cp = line.find(')', cb + 2);
				if (cp != std::string::npos) {
					std::string lbl = line.substr(i + 1, cb - (i + 1));
					std::string url = line.substr(cb + 2, cp - (cb + 2));
					out += "<a href=\"" + EscapeHtml(url) + "\">" + EscapeHtml(lbl) + "</a>";
					i = cp + 1;
					continue;
				}
			}
		}
		if (line[i] == '*') {
			size_t end = line.find('*', i + 1);
			if (end != std::string::npos && end > i + 1) {
				out += "<em>" + FormatInlineHtml(line.substr(i + 1, end - (i + 1))) + "</em>";
				i = end + 1;
				continue;
			}
		}
		out += EscapeHtml(std::string(1, line[i]));
		++i;
	}
	return out;
}

static std::string StripInlineMarkdown(const std::string& line)
{
	std::string out;
	size_t i = 0;
	while (i < line.size()) {
		if (line[i] == '`') {
			size_t end = line.find('`', i + 1);
			if (end != std::string::npos) {
				out += line.substr(i + 1, end - (i + 1));
				i = end + 1;
				continue;
			}
		}
		if (i + 1 < line.size() && ((line[i] == '*' && line[i + 1] == '*')
			|| (line[i] == '~' && line[i + 1] == '~')
			|| (line[i] == '=' && line[i + 1] == '='))) {
			std::string needle(2, line[i]);
			size_t end = line.find(needle, i + 2);
			if (end != std::string::npos) {
				out += StripInlineMarkdown(line.substr(i + 2, end - (i + 2)));
				i = end + 2;
				continue;
			}
		}
		if (i + 1 < line.size() && line[i] == '[' && line[i + 1] == '[') {
			size_t end = line.find("]]", i + 2);
			if (end != std::string::npos) {
				out += line.substr(i + 2, end - (i + 2));
				i = end + 2;
				continue;
			}
		}
		if (line[i] == '[') {
			size_t cb = line.find(']', i + 1);
			if (cb != std::string::npos && cb + 1 < line.size() && line[cb + 1] == '(') {
				size_t cp = line.find(')', cb + 2);
				if (cp != std::string::npos) {
					out += line.substr(i + 1, cb - (i + 1));
					i = cp + 1;
					continue;
				}
			}
		}
		if (line[i] == '*') {
			size_t end = line.find('*', i + 1);
			if (end != std::string::npos && end > i + 1) {
				out += StripInlineMarkdown(line.substr(i + 1, end - (i + 1)));
				i = end + 1;
				continue;
			}
		}
		out.push_back(line[i]);
		++i;
	}
	return out;
}

bool ExportManager::ExportNoteToHtml(DatabaseManager& db, int64_t noteId,
	const entry_ref& dirRef, const char* fileName)
{
	NoteData note;
	if (!db.GetNote(noteId, note))
		return false;

	BDirectory dir(&dirRef);
	if (dir.InitCheck() != B_OK)
		return false;

	BFile outFile(&dir, fileName, B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (outFile.InitCheck() != B_OK)
		return false;

	std::string html = "<!DOCTYPE html>\n<html lang=\"pl\">\n<head>\n<meta charset=\"utf-8\">\n<title>"
		+ EscapeHtml(note.title) + "</title>\n<style>"
		"body{font-family:sans-serif;max-width:820px;margin:2rem auto;padding:0 1rem;line-height:1.6;color:#222}"
		"pre{background:#f4f6f8;padding:12px 16px;border-radius:6px;border:1px solid #e2e8f0;overflow-x:auto}"
		"code{font-family:monospace;background:#f4f6f8;padding:2px 5px;border-radius:4px}"
		"pre code{background:none;padding:0}"
		"blockquote{border-left:4px solid #3182ce;margin:0.8rem 0;padding:4px 14px;color:#4a5568;background:#f8fafc}"
		"mark{background:#fefcbf;padding:1px 4px;border-radius:3px}"
		"img{max-width:100%;height:auto;border-radius:6px}"
		"</style>\n</head>\n<body>\n<h1>" + EscapeHtml(note.title) + "</h1>\n<hr>\n";

	std::istringstream stream(note.body);
	std::string line;
	bool inCode = false;
	while (std::getline(stream, line)) {
		if (!line.empty() && line.back() == 13) line.pop_back();
		std::string trimmed = line;
		while (!trimmed.empty() && (trimmed.front() == ' ' || trimmed.front() == '\t'))
			trimmed.erase(0, 1);

		if (trimmed.rfind("```", 0) == 0) {
			html += inCode ? "</code></pre>\n" : "<pre><code>";
			inCode = !inCode;
			continue;
		}
		if (inCode) {
			html += EscapeHtml(line) + "\n";
			continue;
		}
		if (line.rfind("### ", 0) == 0) html += "<h3>" + FormatInlineHtml(line.substr(4)) + "</h3>\n";
		else if (line.rfind("## ", 0) == 0) html += "<h2>" + FormatInlineHtml(line.substr(3)) + "</h2>\n";
		else if (line.rfind("# ", 0) == 0) html += "<h1>" + FormatInlineHtml(line.substr(2)) + "</h1>\n";
		else if (line.rfind("> ", 0) == 0) html += "<blockquote>" + FormatInlineHtml(line.substr(2)) + "</blockquote>\n";
		else if (line.rfind("- [x] ", 0) == 0 || line.rfind("- [X] ", 0) == 0)
			html += "<p>&#9745; <del>" + FormatInlineHtml(line.substr(6)) + "</del></p>\n";
		else if (line.rfind("- [ ] ", 0) == 0)
			html += "<p>&#9744; " + FormatInlineHtml(line.substr(6)) + "</p>\n";
		else if (line.rfind("- ", 0) == 0 || line.rfind("* ", 0) == 0)
			html += "<p>&bull; " + FormatInlineHtml(line.substr(2)) + "</p>\n";
		else if (line == "---" || line == "***") html += "<hr>\n";
		else if (line.empty()) html += "<br>\n";
		else html += "<p>" + FormatInlineHtml(line) + "</p>\n";
	}
	if (inCode) html += "</code></pre>\n";
	html += "</body>\n</html>\n";

	outFile.Write(html.data(), html.size());
	return true;
}

static std::string SanitizePdfText(const std::string& raw)
{
	std::string out;
	out.reserve(raw.size());
	for (size_t i = 0; i < raw.size(); ++i) {
		unsigned char c = static_cast<unsigned char>(raw[i]);
		if (c == 0xC2 && i + 1 < raw.size() && static_cast<unsigned char>(raw[i + 1]) == 0xA0) {
			out.push_back(' ');
			++i;
		} else if (c >= 0x20 || c == '\t') {
			if (c == '\t') out += "    ";
			else out.push_back(static_cast<char>(c));
		}
	}
	return out;
}

bool ExportManager::ExportNoteToPdf(DatabaseManager& db, int64_t noteId,
	const entry_ref& dirRef, const char* fileName)
{
	NoteData note;
	if (!db.GetNote(noteId, note))
		return false;

	BPath dirPath(&dirRef);
	if (dirPath.InitCheck() != B_OK)
		return false;
	dirPath.Append(fileName);

	HPDF_Doc pdf = HPDF_New(nullptr, nullptr);
	if (pdf == nullptr)
		return false;

	HPDF_UseUTFEncodings(pdf);
	HPDF_SetCurrentEncoder(pdf, "UTF-8");

	const char* regTtf = "/boot/system/data/fonts/ttfonts/NotoSans-Regular.ttf";
	const char* boldTtf = "/boot/system/data/fonts/ttfonts/NotoSans-Bold.ttf";
	const char* monoTtf = "/boot/system/data/fonts/ttfonts/NotoSansMono-Regular.ttf";
	const char* regName = HPDF_LoadTTFontFromFile(pdf, regTtf, HPDF_TRUE);
	const char* boldName = HPDF_LoadTTFontFromFile(pdf, boldTtf, HPDF_TRUE);
	const char* monoName = HPDF_LoadTTFontFromFile(pdf, monoTtf, HPDF_TRUE);

	HPDF_Font fontReg = (regName != nullptr) ? HPDF_GetFont(pdf, regName, "UTF-8") : HPDF_GetFont(pdf, "Helvetica", nullptr);
	HPDF_Font fontBold = (boldName != nullptr) ? HPDF_GetFont(pdf, boldName, "UTF-8") : fontReg;
	HPDF_Font fontMono = (monoName != nullptr) ? HPDF_GetFont(pdf, monoName, "UTF-8") : fontReg;

	HPDF_Page page = HPDF_AddPage(pdf);
	HPDF_Page_SetSize(page, HPDF_PAGE_SIZE_A4, HPDF_PAGE_PORTRAIT);

	float pageW = HPDF_Page_GetWidth(page);
	float pageH = HPDF_Page_GetHeight(page);
	float marginX = 50.0f;
	float marginY = 54.0f;
	float maxW = pageW - 2.0f * marginX;
	float y = pageH - marginY;

	auto newPage = [&]() {
		page = HPDF_AddPage(pdf);
		HPDF_Page_SetSize(page, HPDF_PAGE_SIZE_A4, HPDF_PAGE_PORTRAIT);
		y = pageH - marginY;
	};

	auto emitLine = [&](const std::string& lineStr, HPDF_Font fnt, float size, float step, bool isCodeBox, bool isQuote) {
		if (y < marginY) newPage();
		float xPos = marginX;
		if (isCodeBox) {
			HPDF_Page_SetRGBFill(page, 0.94f, 0.96f, 0.98f);
			HPDF_Page_Rectangle(page, marginX, y - step * 0.28f, maxW, step);
			HPDF_Page_Fill(page);
			HPDF_Page_SetRGBFill(page, 0.12f, 0.15f, 0.20f);
			xPos += 8.0f;
		} else if (isQuote) {
			HPDF_Page_SetRGBFill(page, 0.20f, 0.50f, 0.85f);
			HPDF_Page_Rectangle(page, marginX + 2.0f, y - step * 0.25f, 2.5f, step);
			HPDF_Page_Fill(page);
			HPDF_Page_SetRGBFill(page, 0.32f, 0.36f, 0.42f);
			xPos += 12.0f;
		} else {
			HPDF_Page_SetRGBFill(page, 0.08f, 0.09f, 0.11f);
		}
		HPDF_Page_SetFontAndSize(page, fnt, size);
		HPDF_Page_BeginText(page);
		HPDF_Page_TextOut(page, xPos, y, lineStr.c_str());
		HPDF_Page_EndText(page);
		y -= step;
	};

	auto drawWrapped = [&](const std::string& rawText, HPDF_Font fnt, float size, bool isCodeBox = false, bool isQuote = false) {
		std::string clean = isCodeBox ? rawText : StripInlineMarkdown(rawText);
		std::string text = SanitizePdfText(clean);
		float lineStep = size * 1.45f;
		float availW = isCodeBox ? (maxW - 16.0f) : (isQuote ? (maxW - 14.0f) : maxW);
		if (text.empty()) {
			if (isCodeBox) emitLine(" ", fnt, size, lineStep, true, false);
			else { y -= lineStep * 0.65f; if (y < marginY) newPage(); }
			return;
		}
		HPDF_Page_SetFontAndSize(page, fnt, size);
		std::string cur;
		size_t i = 0;
		while (i < text.size()) {
			size_t sp = text.find(' ', i);
			std::string tok = (sp == std::string::npos) ? text.substr(i) : text.substr(i, sp - i + 1);
			if (!cur.empty() && HPDF_Page_TextWidth(page, (cur + tok).c_str()) > availW) {
				emitLine(cur, fnt, size, lineStep, isCodeBox, isQuote);
				cur.clear();
			}
			while (HPDF_Page_TextWidth(page, (cur + tok).c_str()) > availW && tok.size() > 1) {
				size_t cut = 1;
				while (cut < tok.size()) {
					size_t nextCut = cut + 1;
					while (nextCut < tok.size() && (static_cast<unsigned char>(tok[nextCut]) & 0xC0) == 0x80)
						++nextCut;
					if (HPDF_Page_TextWidth(page, (cur + tok.substr(0, nextCut)).c_str()) > availW) break;
					cut = nextCut;
				}
				emitLine(cur + tok.substr(0, cut), fnt, size, lineStep, isCodeBox, isQuote);
				cur.clear();
				tok = tok.substr(cut);
			}
			cur += tok;
			if (sp == std::string::npos) break;
			i = sp + 1;
		}
		if (!cur.empty())
			emitLine(cur, fnt, size, lineStep, isCodeBox, isQuote);
	};

	drawWrapped(note.title, fontBold, 18.0f);
	y -= 4.0f;
	HPDF_Page_SetRGBStroke(page, 0.75f, 0.78f, 0.82f);
	HPDF_Page_SetLineWidth(page, 0.8f);
	HPDF_Page_MoveTo(page, marginX, y);
	HPDF_Page_LineTo(page, pageW - marginX, y);
	HPDF_Page_Stroke(page);
	y -= 16.0f;

	std::istringstream stream(note.body);
	std::string line;
	bool inCode = false;
	while (std::getline(stream, line)) {
		if (!line.empty() && line.back() == 13) line.pop_back();
		std::string trimmed = line;
		while (!trimmed.empty() && (trimmed.front() == ' ' || trimmed.front() == '\t'))
			trimmed.erase(0, 1);

		if (trimmed.rfind("```", 0) == 0) {
			inCode = !inCode;
			y -= 4.0f;
			continue;
		}
		if (inCode) {
			drawWrapped(line, fontMono, 9.8f, true, false);
			continue;
		}
		if (line == "---" || line == "***") {
			y -= 6.0f;
			HPDF_Page_SetRGBStroke(page, 0.80f, 0.82f, 0.85f);
			HPDF_Page_MoveTo(page, marginX, y);
			HPDF_Page_LineTo(page, pageW - marginX, y);
			HPDF_Page_Stroke(page);
			y -= 12.0f;
		} else if (line.rfind("### ", 0) == 0) drawWrapped(line.substr(4), fontBold, 12.5f);
		else if (line.rfind("## ", 0) == 0) drawWrapped(line.substr(3), fontBold, 14.0f);
		else if (line.rfind("# ", 0) == 0) drawWrapped(line.substr(2), fontBold, 16.0f);
		else if (line.rfind("> ", 0) == 0) drawWrapped(line.substr(2), fontReg, 10.8f, false, true);
		else if (line.rfind("- [ ] ", 0) == 0) drawWrapped("[ ] " + line.substr(6), fontReg, 11.0f);
		else if (line.rfind("- [x] ", 0) == 0 || line.rfind("- [X] ", 0) == 0) drawWrapped("[x] " + line.substr(6), fontReg, 11.0f);
		else if (line.rfind("- ", 0) == 0 || line.rfind("* ", 0) == 0) drawWrapped("• " + line.substr(2), fontReg, 11.0f);
		else drawWrapped(line, fontReg, 11.0f);
	}

	HPDF_STATUS st = HPDF_SaveToFile(pdf, dirPath.Path());
	HPDF_Free(pdf);
	return (st == HPDF_OK);
}
