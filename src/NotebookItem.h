#ifndef NOTEBOOK_ITEM_H
#define NOTEBOOK_ITEM_H

#include <ListItem.h>
#include <cstdint>
#include <string>

class NotebookItem : public BListItem {
public:
	NotebookItem(int64_t id, const std::string& name);
	int64_t Id() const { return fId; }
	const char* Name() const { return fName.c_str(); }

	void DrawItem(BView* owner, BRect frame, bool complete = false) override;
	void Update(BView* owner, const BFont* font) override;

private:
	int64_t fId;
	std::string fName;
};

#endif // NOTEBOOK_ITEM_H
