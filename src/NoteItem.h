#ifndef NOTE_ITEM_H
#define NOTE_ITEM_H

#include <ListItem.h>
#include <cstdint>
#include <string>

class NoteItem : public BListItem {
public:
	NoteItem(int64_t id, int64_t notebookId, const std::string& title, const std::string& snippet);

	int64_t Id() const { return fId; }
	int64_t NotebookId() const { return fNotebookId; }
	void SetTitle(const std::string& title);
	void SetSnippet(const std::string& snippet);

	void DrawItem(BView* owner, BRect frame, bool complete = false) override;
	void Update(BView* owner, const BFont* font) override;

private:
	int64_t fId;
	int64_t fNotebookId;
	std::string fTitle;
	std::string fSnippet;
};

#endif // NOTE_ITEM_H
