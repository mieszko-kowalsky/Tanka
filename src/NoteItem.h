#ifndef NOTE_ITEM_H
#define NOTE_ITEM_H

#include <ListItem.h>
#include <cstdint>
#include <string>

class NoteItem : public BListItem {
public:
	NoteItem(int64_t id, const std::string& title, const std::string& snippet);

	int64_t Id() const { return fId; }
	void SetTitle(const std::string& title);
	void SetSnippet(const std::string& snippet);

	void DrawItem(BView* owner, BRect frame, bool complete = false) override;
	void Update(BView* owner, const BFont* font) override;

private:
	int64_t fId;
	std::string fTitle;
	std::string fSnippet;
};

#endif // NOTE_ITEM_H
