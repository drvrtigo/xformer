#include "TeletypePatternViewPage.h"

#include "Pages.h"

#include "ui/LedPainter.h"
#include "ui/MatrixMap.h"
#include "ui/KeyboardManager.h"

#include "model/TT2Track.h"
#include "model/TT2MiniTrack.h"
#include "engine/TeletypeNativeOps.h"

#include "core/math/Math.h"
#include "core/utils/StringBuilder.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>

namespace {
constexpr int kRowCount = 8;
constexpr int kRowStartY = 4;
constexpr int kRowStepY = 7;
constexpr int kTextYOffset = 3;

constexpr int kGridX = -6;
constexpr int kGridWidth = 192;
constexpr int kColumnCount = 4;
constexpr int kColumnWidth = 48;
constexpr int kRowLabelX = kGridX + 8;
constexpr int kValueWidth = kColumnWidth - 6;
constexpr int kValueOffsetX = 2;

constexpr int kVarsX = kGridX + kGridWidth + 18;

template<typename Program, typename Runtime>
void drawProgram(
    Canvas &canvas,
    Program &program,
    Runtime &runtime,
    int patternIndex,
    int row,
    int offset,
    bool editingNumber,
    int32_t editBuffer
) {
    int16_t *varPtr = &runtime.variables.a;

    const char *varNames[] = {
        "A",
        "B",
        "C",
        "D",
        "X",
        "Y",
        "Z",
        "T"
    };

    const int varIndices[] = {
        0,
        2,
        4,
        6,
        1,
        3,
        5,
        7
    };

    const int varsValueRight = kVarsX + 18;
    const int varsDotX = varsValueRight + 2;
    const int varsLabelX = varsValueRight + 6;

    const bool turtleShown = runtime.turtle.shown != 0;
    const int turtleX = int(runtime.turtle.position.x);
    const int turtleY = int(runtime.turtle.position.y);

    for (int rowIndex = 0; rowIndex < kRowCount; ++rowIndex) {
        const int visibleRow = offset + rowIndex;
        const int y = kRowStartY + rowIndex * kRowStepY;

        {
            char rowLabel[4];
            std::snprintf(
                rowLabel,
                sizeof(rowLabel),
                "%d",
                visibleRow
            );

            canvas.setColor(
                visibleRow == row
                    ? Color::Bright
                    : Color::Medium
            );

            canvas.drawText(
                kRowLabelX,
                y + kTextYOffset,
                rowLabel
            );
        }

        for (int col = 0; col < kColumnCount; ++col) {
            const auto &pat = program.patterns[col];

            char valueText[12];

            const int16_t value = pat.val[visibleRow];
            const int16_t len = int16_t(pat.len);

            if (editingNumber &&
                col == patternIndex &&
                visibleRow == row) {
                std::snprintf(
                    valueText,
                    sizeof(valueText),
                    "%d",
                    int(editBuffer)
                );
            } else {
                std::snprintf(
                    valueText,
                    sizeof(valueText),
                    "%d",
                    value
                );
            }

            const int textWidth = canvas.textWidth(valueText);

            const int rightX =
                kGridX +
                col * kColumnWidth +
                kValueOffsetX +
                kValueWidth;

            const int x = rightX - textWidth;

            const Color baseColor =
                visibleRow >= len
                    ? Color::Low
                    : Color::Medium;

            const Color valueColor =
                col == patternIndex &&
                visibleRow == row
                    ? Color::Bright
                    : baseColor;

            canvas.setColor(valueColor);
            canvas.drawText(x, y + kTextYOffset, valueText);

            const int16_t start = pat.start;
            const int16_t end = pat.end;

            if (visibleRow >= start && visibleRow <= end) {
                const int glyphX =
                    kGridX +
                    col * kColumnWidth +
                    kColumnWidth - 2;

                canvas.setColor(valueColor);
                canvas.drawText(
                    glyphX,
                    y + kTextYOffset,
                    "|"
                );
            }

            const int16_t idx = pat.idx;

            if (visibleRow == idx) {
                canvas.setColor(Color::Bright);
                canvas.point(rightX, y + 2);
                canvas.point(rightX, y + 3);
            }

            if (turtleShown &&
                turtleX == col &&
                turtleY == visibleRow) {
                const int turtleDrawX =
                    kGridX +
                    col * kColumnWidth +
                    1;

                canvas.setColor(Color::Bright);

                canvas.drawText(
                    turtleDrawX,
                    y + kTextYOffset,
                    "<"
                );
            }
        }

        if (rowIndex < 8) {
            const char *label = varNames[rowIndex];
            const int16_t value = varPtr[varIndices[rowIndex]];

            char valueText[12];

            std::snprintf(
                valueText,
                sizeof(valueText),
                "%d",
                value
            );

            const int valueWidth = canvas.textWidth(valueText);

            canvas.setColor(Color::Medium);

            canvas.drawText(
                varsValueRight - valueWidth,
                y + kTextYOffset,
                valueText
            );

            canvas.drawText(
                varsDotX,
                y + kTextYOffset,
                "."
            );

            canvas.drawText(
                varsLabelX,
                y + kTextYOffset,
                label
            );
        }
    }
}

} // namespace

TeletypePatternViewPage::TeletypePatternViewPage(
    PageManager &manager,
    PageContext &context
) :
    BasePage(manager, context) {
}

bool TeletypePatternViewPage::isMini() const {
    return _project.selectedTrack().trackMode()
        == Track::TrackMode::TeletypeMini;
}

bool TeletypePatternViewPage::isTeletypeTrack() const {
    const auto mode = _project.selectedTrack().trackMode();

    return mode == Track::TrackMode::TeletypeV2 ||
           mode == Track::TrackMode::TeletypeMini;
}

int TeletypePatternViewPage::activeScene() const {
    if (!isMini()) {
        return 0;
    }

    return _engine.selectedTrackEngine().pattern()
        % TT2ConfigMini::SceneCount;
}

void TeletypePatternViewPage::enter() {
    _patternIndex = 0;
    _row = 0;
    _offset = 0;
    _editingNumber = false;
    _editBuffer = 0;
    _fieldEdit = FieldEdit::None;
}

void TeletypePatternViewPage::draw(Canvas &canvas) {
    if (!isTeletypeTrack()) {
        close();
        return;
    }

    const auto mode = _project.selectedTrack().trackMode();

    if (_engine.selectedTrackEngine().trackMode() != mode) {
        close();
        return;
    }

    canvas.setColor(Color::None);
    canvas.fill();
    canvas.setFont(Font::Tele);
    canvas.setBlendMode(BlendMode::Set);

    if (isMini()) {
        FixedStringBuilder<8> sceneLabel(
            "S%d/%d",
            activeScene() + 1,
            TT2ConfigMini::SceneCount
        );

        canvas.setColor(Color::Medium);

        canvas.drawText(
            Width - 2 - canvas.textWidth(sceneLabel),
            8,
            sceneLabel
        );
    }

    Track &track = _project.selectedTrack();

    if (isMini()) {
        auto &miniTrack = track.tt2MiniTrack();

        drawProgram(
            canvas,
            miniTrack.program(activeScene()),
            miniTrack.runtime(),
            _patternIndex,
            _row,
            _offset,
            _editingNumber,
            _editBuffer
        );
    } else {
        auto &fullTrack = track.tt2Track();

        drawProgram(
            canvas,
            fullTrack.program(),
            fullTrack.runtime(),
            _patternIndex,
            _row,
            _offset,
            _editingNumber,
            _editBuffer
        );
    }

    if (_fieldEdit != FieldEdit::None) {
        const char *fieldLabel =
            _fieldEdit == FieldEdit::Length
                ? "LEN"
                : _fieldEdit == FieldEdit::Start
                    ? "STR"
                    : "END";

        char buf[16];

        std::snprintf(
            buf,
            sizeof(buf),
            "%s %d",
            fieldLabel,
            _fieldBuffer
        );

        const int width = canvas.textWidth(buf) + 4;

        canvas.setColor(Color::None);
        canvas.fillRect(0, 56, width, 8);

        canvas.setColor(Color::Bright);
        canvas.drawText(2, 62, buf);
    }
}

void TeletypePatternViewPage::updateLeds(Leds &leds) {
    const bool page = globalKeyState()[Key::Page];

    for (int i = 0; i < 10; ++i) {
        leds.set(MatrixMap::fromStep(i), false, true);
    }

    for (int i = 10; i < 13; ++i) {
        leds.set(MatrixMap::fromStep(i), false, false);
    }

    leds.set(MatrixMap::fromStep(13), true, false);
    leds.set(MatrixMap::fromStep(14), false, false);
    leds.set(MatrixMap::fromStep(15), true, true);

    if (page) {
        for (int i = 4; i <= 6; ++i) {
            const int index = MatrixMap::fromStep(i);

            leds.unmask(index);
            leds.set(index, true, true);
            leds.mask(index);
        }
    }
}

void TeletypePatternViewPage::keyPress(KeyPressEvent &event) {
    if (!isTeletypeTrack()) {
        return;
    }

    const auto &key = event.key();

    if (key.pageModifier()) {
        if (key.isFunction() && key.function() == 4) {
            // Already in Pattern View: consume the navigation chord so the
            // underlying Script View cannot push another Pattern View page.
            event.consume();
            return;
        }

        if (key.isStep()) {
            int step = key.step();

            if (step == 4) {
                setLength();
                event.consume();
                return;
            }

            if (step == 5) {
                setStart();
                event.consume();
                return;
            }

            if (step == 6) {
                setEnd();
                event.consume();
                return;
            }
        }

        // Consume all remaining Page-layer input. Pattern View is the active
        // modal-like interaction surface and should not pass Page chords down
        // to Script View.
        event.consume();
        return;
    }

    if (key.isFunction()) {
        const int fn = key.function();

        if (fn == 4) {
            _manager.pop();
            _manager.pages().teletypeScriptView.setLiveMode(true);

            event.consume();
            return;
        }

        if (fn >= 0 && fn < kColumnCount) {
            setPatternIndex(fn);

            event.consume();
            return;
        }
    }

    if (key.isLeft()) {
        if (key.shiftModifier()) {
            deleteRow();
        } else {
            backspaceDigit();
        }

        event.consume();
        return;
    }

    if (key.isRight()) {
        if (key.shiftModifier()) {
            toggleTurtle();
        } else {
            insertRow();
        }

        event.consume();
        return;
    }

    if (key.isStep()) {
        const int step = key.step();

        int digit = -1;

        if (step >= 0 && step <= 9) {
            digit = step == 9 ? 0 : step + 1;
        }

        if (digit >= 0) {
            insertDigit(digit);

            event.consume();
            return;
        }

        if (step == 13) {
            backspaceDigit();

            event.consume();
            return;
        }

        if (step == 15) {
            commitEdit();

            event.consume();
            return;
        }
    }

    if (key.is(Key::Encoder)) {
        if (key.shiftModifier()) {
            commitEdit();
        } else {
            negateValue();
        }

        event.consume();
        return;
    }
}

void TeletypePatternViewPage::encoder(EncoderEvent &event) {
    if (!isTeletypeTrack()) {
        return;
    }

    moveRow(event.value());

    event.consume();
}

void TeletypePatternViewPage::keyboard(KeyboardEvent &event) {
    if (!isTeletypeTrack()) {
        return;
    }

    const uint8_t keycode = event.keycode();

    if (_fieldEdit != FieldEdit::None) {
        const char fieldChar = event.ch();

        if (fieldChar >= '0' && fieldChar <= '9') {
            _fieldBuffer = clamp(
                _fieldBuffer * 10 + (fieldChar - '0'),
                0,
                TT2_PATTERN_LENGTH
            );

            event.consume();
            return;
        }

        if (keycode == KeyboardEvent::KeyBackspace) {
            _fieldBuffer /= 10;
            event.consume();
            return;
        }

        if (keycode == KeyboardEvent::KeyEnter) {
            commitField();
            _fieldEdit = FieldEdit::None;

            event.consume();
            return;
        }

        if (keycode == KeyboardEvent::KeyEscape) {
            _fieldEdit = FieldEdit::None;

            event.consume();
            return;
        }

        const bool switchField =
            event.alt() &&
            !event.ctrl() &&
            !event.shift() &&
            (keycode == 0x0F ||
             keycode == 0x16 ||
             keycode == 0x08);

        if (!switchField) {
            _fieldEdit = FieldEdit::None;
        }
    }

    if (event.alt() &&
        !event.ctrl() &&
        !event.shift()) {
        const int track = KeyboardManager::hidKeycodeToTrack(keycode);

        if (track >= 0) {
            _project.setSelectedTrackIndex(track);

            event.consume();
            return;
        }
    }

    if (keycode == 0x2F || keycode == 0x30) {
        const int dir = keycode == 0x30 ? 1 : -1;

        int interval = 0;

        if (event.alt() && !event.ctrl()) {
            interval = dir;
        } else if (event.ctrl()) {
            interval = dir * 7;
        } else if (event.shift()) {
            interval = dir * 12;
        }

        Track &track = _project.selectedTrack();

        if (isMini()) {
            auto &pat =
                track.tt2MiniTrack()
                    .program(activeScene())
                    .patterns[_patternIndex];

            if (interval != 0) {
                if (_editingNumber) {
                    _editBuffer = tt2TransposeSemitones(
                        int16_t(_editBuffer),
                        interval
                    );
                } else {
                    _engine.lock();

                    pat.val[_row] = tt2TransposeSemitones(
                        pat.val[_row],
                        interval
                    );

                    _engine.unlock();
                }
            } else {
                _engine.lock();

                const int16_t value = pat.val[_row];

                pat.val[_row] = dir > 0
                    ? value == INT16_MAX
                        ? INT16_MIN
                        : int16_t(value + 1)
                    : value == INT16_MIN
                        ? INT16_MAX
                        : int16_t(value - 1);

                _engine.unlock();

                _editingNumber = false;
            }
        } else {
            auto &pat =
                track.tt2Track()
                    .program()
                    .patterns[_patternIndex];

            if (interval != 0) {
                if (_editingNumber) {
                    _editBuffer = tt2TransposeSemitones(
                        int16_t(_editBuffer),
                        interval
                    );
                } else {
                    _engine.lock();

                    pat.val[_row] = tt2TransposeSemitones(
                        pat.val[_row],
                        interval
                    );

                    _engine.unlock();
                }
            } else {
                _engine.lock();

                const int16_t value = pat.val[_row];

                pat.val[_row] = dir > 0
                    ? value == INT16_MAX
                        ? INT16_MIN
                        : int16_t(value + 1)
                    : value == INT16_MIN
                        ? INT16_MAX
                        : int16_t(value - 1);

                _engine.unlock();

                _editingNumber = false;
            }
        }

        event.consume();
        return;
    }

    if (event.alt() &&
        !event.ctrl() &&
        keycode >= 0x1E &&
        keycode <= 0x27) {
        int semitones = keycode - 0x1E + 1;

        if (semitones == 1) {
            semitones = 11;
        }

        const int interval = event.shift()
            ? -semitones
            : semitones;

        if (_editingNumber) {
            _editBuffer = tt2TransposeSemitones(
                int16_t(_editBuffer),
                interval
            );
        } else {
            Track &track = _project.selectedTrack();

            _engine.lock();

            if (isMini()) {
                auto &pat =
                    track.tt2MiniTrack()
                        .program(activeScene())
                        .patterns[_patternIndex];

                pat.val[_row] = tt2TransposeSemitones(
                    pat.val[_row],
                    interval
                );
            } else {
                auto &pat =
                    track.tt2Track()
                        .program()
                        .patterns[_patternIndex];

                pat.val[_row] = tt2TransposeSemitones(
                    pat.val[_row],
                    interval
                );
            }

            _engine.unlock();
        }

        event.consume();
        return;
    }

    if (event.shift() &&
        !event.alt() &&
        !event.ctrl()) {
        if (keycode == 0x0F) {
            setLength();
            event.consume();
            return;
        }

        if (keycode == 0x16) {
            setStart();
            event.consume();
            return;
        }

        if (keycode == 0x08) {
            setEnd();
            event.consume();
            return;
        }
    }

    if (event.alt() &&
        !event.ctrl() &&
        !event.shift()) {
        const FieldEdit field =
            keycode == 0x0F
                ? FieldEdit::Length
                : keycode == 0x16
                    ? FieldEdit::Start
                    : keycode == 0x08
                        ? FieldEdit::End
                        : FieldEdit::None;

        if (field != FieldEdit::None) {
            Track &track = _project.selectedTrack();

            _fieldEdit = field;

            if (isMini()) {
                auto &pat =
                    track.tt2MiniTrack()
                        .program(activeScene())
                        .patterns[_patternIndex];

                _fieldBuffer =
                    field == FieldEdit::Length
                        ? int(pat.len)
                        : field == FieldEdit::Start
                            ? int(pat.start)
                            : int(pat.end);
            } else {
                const auto &pat =
                    track.tt2Track()
                        .program()
                        .patterns[_patternIndex];

                _fieldBuffer =
                    field == FieldEdit::Length
                        ? int(pat.len)
                        : field == FieldEdit::Start
                            ? int(pat.start)
                            : int(pat.end);
            }

            _editingNumber = false;

            event.consume();
            return;
        }
    }

    if (event.ctrl()) {
        switch (keycode) {
        case KeyboardEvent::KeyHome:
            _row = 0;
            _offset = 0;
            _editingNumber = false;

            event.consume();
            return;

        case KeyboardEvent::KeyEnd:
            _row = TT2_PATTERN_LENGTH - 1;
            ensureRowVisible();
            _editingNumber = false;

            event.consume();
            return;

        case 0x06:
            if (_editingNumber) {
                _valueCopyBuffer = int16_t(_editBuffer);
            } else {
                Track &track = _project.selectedTrack();

                if (isMini()) {
                    auto &pat =
                    track.tt2MiniTrack()
                        .program(activeScene())
                        .patterns[_patternIndex];

                    _valueCopyBuffer = pat.val[_row];
                } else {
                    const auto &pat =
                        track.tt2Track()
                            .program()
                            .patterns[_patternIndex];

                    _valueCopyBuffer = pat.val[_row];
                }
            }

            showMessage("VALUE COPIED");

            event.consume();
            return;

        case 0x19:
            {
                Track &track = _project.selectedTrack();

                _engine.lock();

                if (isMini()) {
                    auto &pat =
                    track.tt2MiniTrack()
                        .program(activeScene())
                        .patterns[_patternIndex];

                    pat.val[_row] = _valueCopyBuffer;
                } else {
                    auto &pat =
                        track.tt2Track()
                            .program()
                            .patterns[_patternIndex];

                    pat.val[_row] = _valueCopyBuffer;
                }

                _engine.unlock();

                _editingNumber = false;
            }

            event.consume();
            return;

        case 0x1B:
            {
                Track &track = _project.selectedTrack();

                if (isMini()) {
                    auto &pat =
                    track.tt2MiniTrack()
                        .program(activeScene())
                        .patterns[_patternIndex];

                    _valueCopyBuffer = pat.val[_row];
                } else {
                    const auto &pat =
                        track.tt2Track()
                            .program()
                            .patterns[_patternIndex];

                    _valueCopyBuffer = pat.val[_row];
                }

                deleteRow();
                showMessage("VALUE CUT");
            }

            event.consume();
            return;

        default:
            return;
        }
    }

    if (keycode == KeyboardEvent::KeyUp) {
        if (event.alt()) {
            _row = std::max(_row - 8, 0);
            ensureRowVisible();
        } else {
            moveRow(-1);
        }

        _editingNumber = false;

        event.consume();
        return;
    }

    if (keycode == KeyboardEvent::KeyDown) {
        if (event.alt()) {
            _row = std::min(
                _row + 8,
                TT2_PATTERN_LENGTH - 1
            );

            ensureRowVisible();
        } else {
            moveRow(1);
        }

        _editingNumber = false;

        event.consume();
        return;
    }

    if (keycode == KeyboardEvent::KeyLeft) {
        if (event.alt()) {
            setPatternIndex(0);
        } else {
            setPatternIndex(
                std::max(_patternIndex - 1, 0)
            );
        }

        _editingNumber = false;

        event.consume();
        return;
    }

    if (keycode == KeyboardEvent::KeyRight) {
        if (event.alt()) {
            setPatternIndex(kColumnCount - 1);
        } else {
            setPatternIndex(
                std::min(
                    _patternIndex + 1,
                    kColumnCount - 1
                )
            );
        }

        _editingNumber = false;

        event.consume();
        return;
    }

    if (keycode == KeyboardEvent::KeyEnter) {
        if (event.shift()) {
            insertRow();
        } else {
            commitEdit();

            if (_row < TT2_PATTERN_LENGTH - 1) {
                _row += 1;
                ensureRowVisible();
            }
        }

        event.consume();
        return;
    }

    if (keycode == KeyboardEvent::KeyBackspace) {
        backspaceDigit();

        event.consume();
        return;
    }

    if (keycode == KeyboardEvent::KeyDelete) {
        deleteRow();

        event.consume();
        return;
    }

    if (keycode == KeyboardEvent::KeyEscape) {
        _editingNumber = false;

        event.consume();
        return;
    }

    if (keycode == KeyboardEvent::KeySpace) {
        Track &track = _project.selectedTrack();

        _engine.lock();

        if (isMini()) {
            auto &pat =
                    track.tt2MiniTrack()
                        .program(activeScene())
                        .patterns[_patternIndex];

            pat.val[_row] = pat.val[_row] ? 0 : 1;
        } else {
            auto &pat =
                track.tt2Track()
                    .program()
                    .patterns[_patternIndex];

            pat.val[_row] = pat.val[_row] ? 0 : 1;
        }

        _engine.unlock();

        _editingNumber = false;

        event.consume();
        return;
    }

    if (event.ch() == '-' || event.ch() == '_') {
        negateValue();

        event.consume();
        return;
    }

    const char ch = event.ch();

    if (ch >= '0' && ch <= '9') {
        insertDigit(ch - '0');

        event.consume();
        return;
    }

    BasePage::keyboard(event);
}

void TeletypePatternViewPage::setPatternIndex(int pattern) {
    if (pattern < 0 || pattern >= kColumnCount) {
        return;
    }

    _patternIndex = pattern;
    _editingNumber = false;
}

void TeletypePatternViewPage::moveRow(int delta) {
    if (delta == 0) {
        return;
    }

    _row = clamp(
        _row + delta,
        0,
        TT2_PATTERN_LENGTH - 1
    );

    ensureRowVisible();

    _editingNumber = false;
}

void TeletypePatternViewPage::ensureRowVisible() {
    if (_row < _offset) {
        _offset = _row;
    } else if (_row >= _offset + kRowCount) {
        _offset = _row - (kRowCount - 1);
    }

    _offset = clamp(
        _offset,
        0,
        TT2_PATTERN_LENGTH - kRowCount
    );
}

void TeletypePatternViewPage::commitEdit() {
    if (!_editingNumber) {
        return;
    }

    const int16_t value = clamp<int32_t>(
        _editBuffer,
        INT16_MIN,
        INT16_MAX
    );

    Track &track = _project.selectedTrack();

    _engine.lock();

    if (isMini()) {
        auto &pat =
                    track.tt2MiniTrack()
                        .program(activeScene())
                        .patterns[_patternIndex];

        pat.val[_row] = value;

        if (_row >= int(pat.len) &&
            pat.len < TT2_PATTERN_LENGTH) {
            pat.len = uint16_t(_row + 1);
        }
    } else {
        auto &pat =
                track.tt2Track()
                    .program()
                    .patterns[_patternIndex];

        pat.val[_row] = value;

        if (_row >= int(pat.len) &&
            pat.len < TT2_PATTERN_LENGTH) {
            pat.len = uint16_t(_row + 1);
        }
    }

    _engine.unlock();

    _editingNumber = false;
}

void TeletypePatternViewPage::backspaceDigit() {
    if (!_editingNumber) {
        Track &track = _project.selectedTrack();

        if (isMini()) {
            auto &pat =
                    track.tt2MiniTrack()
                        .program(activeScene())
                        .patterns[_patternIndex];

            _editBuffer = pat.val[_row];
        } else {
            auto &pat =
                track.tt2Track()
                    .program()
                    .patterns[_patternIndex];

            _editBuffer = pat.val[_row];
        }

        _editingNumber = true;
    }

    _editBuffer /= 10;
}

void TeletypePatternViewPage::insertDigit(int digit) {
    if (!_editingNumber) {
        _editingNumber = true;
        _editBuffer = 0;
    }

    const int32_t next = _editBuffer * 10 + digit;

    if (next <= INT16_MAX && next >= INT16_MIN) {
        _editBuffer = next;
    }
}

void TeletypePatternViewPage::insertRow() {
    Track &track = _project.selectedTrack();
    const int index = _row;

    _engine.lock();

    if (isMini()) {
        auto &pat =
                    track.tt2MiniTrack()
                        .program(activeScene())
                        .patterns[_patternIndex];

        const int len = int(pat.len);
        const int16_t value = pat.val[index];
        const int maxIndex = std::min(
            len,
            TT2_PATTERN_LENGTH - 1
        );

        if (maxIndex >= index) {
            for (int i = maxIndex; i > index; --i) {
                pat.val[i] = pat.val[i - 1];
            }

            if (len < TT2_PATTERN_LENGTH - 1) {
                pat.len = uint16_t(len + 1);
            }
        } else if (index >= len &&
                   index < TT2_PATTERN_LENGTH) {
            pat.len = uint16_t(index + 1);
        }

        pat.val[index] = value;
    } else {
        auto &pat =
                track.tt2Track()
                    .program()
                    .patterns[_patternIndex];

        const int len = int(pat.len);
        const int16_t value = pat.val[index];
        const int maxIndex = std::min(
            len,
            TT2_PATTERN_LENGTH - 1
        );

        if (maxIndex >= index) {
            for (int i = maxIndex; i > index; --i) {
                pat.val[i] = pat.val[i - 1];
            }

            if (len < TT2_PATTERN_LENGTH - 1) {
                pat.len = uint16_t(len + 1);
            }
        } else if (index >= len &&
                   index < TT2_PATTERN_LENGTH) {
            pat.len = uint16_t(index + 1);
        }

        pat.val[index] = value;
    }

    _engine.unlock();

    _editingNumber = false;
}

void TeletypePatternViewPage::deleteRow() {
    Track &track = _project.selectedTrack();
    const int index = _row;
    int newLen = 0;

    _engine.lock();

    if (isMini()) {
        auto &pat =
                    track.tt2MiniTrack()
                        .program(activeScene())
                        .patterns[_patternIndex];

        const int len = int(pat.len);

        if (len <= 0) {
            _engine.unlock();
            return;
        }

        newLen = len;

        if (index < len) {
            for (int i = index; i < len - 1; ++i) {
                pat.val[i] = pat.val[i + 1];
            }

            newLen = len - 1;
            pat.len = uint16_t(newLen);
        }
    } else {
        auto &pat =
                track.tt2Track()
                    .program()
                    .patterns[_patternIndex];

        const int len = int(pat.len);

        if (len <= 0) {
            _engine.unlock();
            return;
        }

        newLen = len;

        if (index < len) {
            for (int i = index; i < len - 1; ++i) {
                pat.val[i] = pat.val[i + 1];
            }

            newLen = len - 1;
            pat.len = uint16_t(newLen);
        }
    }

    _engine.unlock();

    const int maxRow = std::max(newLen - 1, 0);

    _row = clamp(_row, 0, maxRow);
    ensureRowVisible();

    _editingNumber = false;
}

void TeletypePatternViewPage::negateValue() {
    if (_editingNumber) {
        _editBuffer = -_editBuffer;
        return;
    }

    Track &track = _project.selectedTrack();

    if (isMini()) {
        auto &pat =
                    track.tt2MiniTrack()
                        .program(activeScene())
                        .patterns[_patternIndex];

        _editBuffer = -pat.val[_row];
    } else {
        auto &pat =
                    track.tt2Track()
                        .program()
                        .patterns[_patternIndex];

        _editBuffer = -pat.val[_row];
    }

    _editingNumber = true;
}

void TeletypePatternViewPage::toggleTurtle() {
    Track &track = _project.selectedTrack();

    _engine.lock();

    if (isMini()) {
        auto &runtime = track.tt2MiniTrack().runtime();

        runtime.turtle.shown = runtime.turtle.shown
            ? 0
            : 1;
    } else {
        auto &runtime = track.tt2Track().runtime();

        runtime.turtle.shown = runtime.turtle.shown
            ? 0
            : 1;
    }

    _engine.unlock();
}

void TeletypePatternViewPage::setLength() {
    Track &track = _project.selectedTrack();

    _engine.lock();

    if (isMini()) {
        auto &pat =
                    track.tt2MiniTrack()
                        .program(activeScene())
                        .patterns[_patternIndex];

        pat.len = uint16_t(
            clamp(
                _row + 1,
                0,
                TT2_PATTERN_LENGTH
            )
        );
    } else {
        auto &pat =
                track.tt2Track()
                    .program()
                    .patterns[_patternIndex];

        pat.len = uint16_t(
            clamp(
                _row + 1,
                0,
                TT2_PATTERN_LENGTH
            )
        );
    }

    _engine.unlock();

    _editingNumber = false;
}

void TeletypePatternViewPage::setStart() {
    Track &track = _project.selectedTrack();

    _engine.lock();

    if (isMini()) {
        auto &pat =
            track.tt2MiniTrack()
                .program(activeScene())
                .patterns[_patternIndex];

        pat.start = int16_t(_row);
    } else {
        auto &pat =
            track.tt2Track()
                .program()
                .patterns[_patternIndex];

        pat.start = int16_t(_row);
    }

    _engine.unlock();

    _editingNumber = false;
}

void TeletypePatternViewPage::setEnd() {
    Track &track = _project.selectedTrack();

    _engine.lock();

    if (isMini()) {
        auto &pat =
                    track.tt2MiniTrack()
                        .program(activeScene())
                        .patterns[_patternIndex];

        pat.end = int16_t(_row);
    } else {
        auto &pat =
                    track.tt2Track()
                        .program()
                        .patterns[_patternIndex];

        pat.end = int16_t(_row);
    }

    _engine.unlock();

    _editingNumber = false;
}

void TeletypePatternViewPage::commitField() {
    Track &track = _project.selectedTrack();

    _engine.lock();

    if (isMini()) {
        auto &pat =
                    track.tt2MiniTrack()
                        .program(activeScene())
                        .patterns[_patternIndex];

        if (_fieldEdit == FieldEdit::Length) {
            pat.len = uint16_t(
                clamp(
                    _fieldBuffer,
                    0,
                    TT2_PATTERN_LENGTH
                )
            );
        } else if (_fieldEdit == FieldEdit::Start) {
            pat.start = int16_t(
                clamp(
                    _fieldBuffer,
                    0,
                    TT2_PATTERN_LENGTH - 1
                )
            );
        } else if (_fieldEdit == FieldEdit::End) {
            pat.end = int16_t(
                clamp(
                    _fieldBuffer,
                    0,
                    TT2_PATTERN_LENGTH - 1
                )
            );
        }
    } else {
        auto &pat =
            track.tt2Track()
                .program()
                .patterns[_patternIndex];

        if (_fieldEdit == FieldEdit::Length) {
            pat.len = uint16_t(
                clamp(
                    _fieldBuffer,
                    0,
                    TT2_PATTERN_LENGTH
                )
            );
        } else if (_fieldEdit == FieldEdit::Start) {
            pat.start = int16_t(
                clamp(
                    _fieldBuffer,
                    0,
                    TT2_PATTERN_LENGTH - 1
                )
            );
        } else if (_fieldEdit == FieldEdit::End) {
            pat.end = int16_t(
                clamp(
                    _fieldBuffer,
                    0,
                    TT2_PATTERN_LENGTH - 1
                )
            );
        }
    }

    _engine.unlock();
}