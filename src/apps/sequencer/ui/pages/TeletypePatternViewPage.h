#pragma once

#include "BasePage.h"

class TeletypePatternViewPage : public BasePage {
public:
    TeletypePatternViewPage(PageManager &manager, PageContext &context);

    bool isModal() const override { return true; }

    void enter() override;
    void draw(Canvas &canvas) override;
    void updateLeds(Leds &leds) override;
    void keyPress(KeyPressEvent &event) override;
    void encoder(EncoderEvent &event) override;
    void keyboard(KeyboardEvent &event) override;

private:
    bool isMini() const;
    bool isTeletypeTrack() const;
    int activeScene() const;

    void setPatternIndex(int pattern);
    void moveRow(int delta);
    void ensureRowVisible();
    void commitEdit();
    void backspaceDigit();
    void insertDigit(int digit);
    void insertRow();
    void deleteRow();
    void negateValue();
    void toggleTurtle();
    void setLength();
    void setStart();
    void setEnd();
    void commitField();

    enum class FieldEdit {
        None,
        Length,
        Start,
        End,
    };

    int _patternIndex = 0;
    int _row = 0; // Absolute row: 0..63.
    int _offset = 0;
    bool _editingNumber = false;
    int32_t _editBuffer = 0;
    int16_t _valueCopyBuffer = 0;
    FieldEdit _fieldEdit = FieldEdit::None;
    int _fieldBuffer = 0;
};