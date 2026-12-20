#ifndef LINE_NUMBER_VIEW_H
#define LINE_NUMBER_VIEW_H

#include <Font.h>
#include <View.h>

class BTextView;

class LineNumberView : public BView {
public:
	LineNumberView(BTextView* editor);

	void SetEditorStyle(const BFont& font, rgb_color editorBg);
	void Draw(BRect updateRect) override;

private:
	BTextView* fEditor;
	BFont fFont;
	rgb_color fBgColor;
	rgb_color fTextColor;
	rgb_color fBorderColor;
};

#endif // LINE_NUMBER_VIEW_H
