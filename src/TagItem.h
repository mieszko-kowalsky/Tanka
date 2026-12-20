#ifndef TAG_ITEM_H
#define TAG_ITEM_H

#include <ListItem.h>
#include <cstdint>
#include <string>

class TagItem : public BListItem {
public:
	TagItem(const std::string& name, int32_t count);

	const std::string& TagName() const { return fName; }
	int32_t Count() const { return fCount; }

	void DrawItem(BView* owner, BRect frame, bool complete = false) override;
	void Update(BView* owner, const BFont* font) override;

private:
	std::string fName;
	int32_t fCount;
};

#endif // TAG_ITEM_H
