#include "display.h"
#include "font.h"
#include <pgmspace.h>

const uint8_t *Display::getAsciiArray(uint8_t ch) const {
  switch (ch) {
    case '0': return s_0;
    case '1': return s_1;
    case '2': return s_2;
    case '3': return s_3;
    case '4': return s_4;
    case '5': return s_5;
    case '6': return s_6;
    case '7': return s_7;
    case '8': return s_8;
    case '9': return s_9;
    case 'a': return s_a;
    case 'b': return s_b;
    case 'c': return s_c;
    case 'd': return s_d;
    case 'e': return s_e;
    case 'f': return s_f;
    case 'g': return s_g;
    case 'h': return s_h;
    case 'i': return s_i;
    case 'j': return s_j;
    case 'k': return s_k;
    case 'l': return s_l;
    case 'm': return s_m;
    case 'n': return s_n;
    case 'o': return s_o;
    case 'p': return s_p;
    case 'r': return s_r;
    case 's': return s_s;
    case 't': return s_t;
    case 'u': return s_u;
    case 'v': return s_v;
    case 'w': return s_w;
    case 'q': return s_q;
    case 'x': return s_x;
    case 'y': return s_y;
    case 'z': return s_z;
    case 'A': return s_A;
    case 'B': return s_B;
    case 'C': return s_C;
    case 'D': return s_D;
    case 'E': return s_E;
    case 'F': return s_F;
    case 'G': return s_G;
    case 'H': return s_H;
    case 'I': return s_I;
    case 'J': return s_J;
    case 'K': return s_K;
    case 'L': return s_L;
    case 'M': return s_M;
    case 'N': return s_N;
    case 'O': return s_O;
    case 'P': return s_P;
    case 'R': return s_R;
    case 'S': return s_S;
    case 'T': return s_T;
    case 'U': return s_U;
    case 'V': return s_V;
    case 'W': return s_W;
    case 'Q': return s_Q;
    case 'X': return s_X;
    case 'Y': return s_Y;
    case 'Z': return s_Z;
    case ' ': return s_0x20;
    case '!': return s_0x21;
    case '\"': return s_0x22;
    case '#': return s_0x23;
    case '$': return s_0x24;
    case '%': return s_0x25;
    case '&': return s_0x26;
    case '\'': return s_0x27;
    case '(': return s_0x28;
    case ')': return s_0x29;
    case '*': return s_0x2a;
    case '+': return s_0x2b;
    case ',': return s_0x2c;
    case '-': return s_0x2d;
    case '.': return s_0x2e;
    case '/': return s_0x2f;
    case ':': return s_0x3a;
    case ';': return s_0x3b;
    case '<': return s_0x3c;
    case '=': return s_0x3d;
    case '>': return s_0x3e;
    case '?': return s_0x3f;
    case '@': return s_0x40;
    case '[': return s_0x5b;
    case '\\': return s_0x5c;
    case ']': return s_0x5d;
    case '^': return s_0x5e;
    case '_': return s_0x5f;
    case '`': return s_0x60;
    case '{': return s_0x7b;
    case '|': return s_0x7c;
    case '}': return s_0x7d;
    case '~': return s_0x7e;
    default:
      return s_0x3f;
  }
}

const uint8_t *Display::getCyrillicArray(unsigned short ch) const {
  switch (ch) {
    case 0xd081: return cyr_d081;
    case 0xd083: return cyr_d083;
    case 0xd084: return cyr_d084;
    case 0xd085: return s_S;
    case 0xd086: return s_I;
    case 0xd087: return cyr_d087;
    case 0xd088: return s_J;
    case 0xd08c: return cyr_d08c;
    case 0xd08d: return cyr_d08d;
    case 0xd08e: return cyr_d08e;
    case 0xd090: return cyr_d090;
    case 0xd091: return cyr_d091;
    case 0xd092: return cyr_d092;
    case 0xd093: return cyr_d093;
    case 0xd094: return cyr_d094;
    case 0xd095: return cyr_d095;
    case 0xd096: return cyr_d096;
    case 0xd097: return cyr_d097;
    case 0xd098: return cyr_d098;
    case 0xd099: return cyr_d099;
    case 0xd09a: return cyr_d09a;
    case 0xd09b: return cyr_d09b;
    case 0xd09c: return cyr_d09c;
    case 0xd09d: return cyr_d09d;
    case 0xd09e: return cyr_d09e;
    case 0xd09f: return cyr_d09f;
    case 0xd0a0: return cyr_d0a0;
    case 0xd0a1: return cyr_d0a1;
    case 0xd0a2: return cyr_d0a2;
    case 0xd0a3: return cyr_d0a3;
    case 0xd0a4: return cyr_d0a4;
    case 0xd0a5: return cyr_d0a5;
    case 0xd0a6: return cyr_d0a6;
    case 0xd0a7: return cyr_d0a7;
    case 0xd0a8: return cyr_d0a8;
    case 0xd0a9: return cyr_d0a9;
    case 0xd0aa: return cyr_d0aa;
    case 0xd0ab: return cyr_d0ab;
    case 0xd0ac: return cyr_d0ac;
    case 0xd0ad: return cyr_d0ad;
    case 0xd0ae: return cyr_d0ae;
    case 0xd0af: return cyr_d0af;
    case 0xd0b0: return cyr_d0b0;
    case 0xd0b1: return cyr_d0b1;
    case 0xd0b2: return cyr_d0b2;
    case 0xd0b3: return cyr_d0b3;
    case 0xd0b4: return cyr_d0b4;
    case 0xd0b5: return cyr_d0b5;
    case 0xd0b6: return cyr_d0b6;
    case 0xd0b7: return cyr_d0b7;
    case 0xd0b8: return cyr_d0b8;
    case 0xd0b9: return cyr_d0b9;
    case 0xd0ba: return cyr_d0ba;
    case 0xd0bb: return cyr_d0bb;
    case 0xd0bc: return cyr_d0bc;
    case 0xd0bd: return cyr_d0bd;
    case 0xd0be: return cyr_d0be;
    case 0xd0bf: return cyr_d0bf;
    case 0xd180: return cyr_d180;
    case 0xd181: return cyr_d181;
    case 0xd182: return cyr_d182;
    case 0xd183: return cyr_d183;
    case 0xd184: return cyr_d184;
    case 0xd185: return cyr_d185;
    case 0xd186: return cyr_d186;
    case 0xd187: return cyr_d187;
    case 0xd188: return cyr_d188;
    case 0xd189: return cyr_d189;
    case 0xd18a: return cyr_d18a;
    case 0xd18b: return cyr_d18b;
    case 0xd18c: return cyr_d18c;
    case 0xd18d: return cyr_d18d;
    case 0xd18e: return cyr_d18e;
    case 0xd18f: return cyr_d18f;
    case 0xd191: return cyr_d191;
    case 0xd193: return cyr_d193;
    case 0xd194: return cyr_d194;
    case 0xd195: return s_s;
    case 0xd196: return s_i;
    case 0xd197: return cyr_d197;
    case 0xd198: return s_j;
    case 0xd19c: return cyr_d19c;
    case 0xd19d: return cyr_d19d;
    case 0xd19e: return cyr_d19e;
    case 0xd290: return cyr_d290;
    case 0xd291: return cyr_d291;
    default:
      return s_0x3f;
  }
}

uint8_t Display::reverseChar(uint8_t ch) const {
  uint8_t reversed = 0;
  for (int i = 0, t = 7; i < 8; i++, t--) {
    reversed |= ((ch >> i) & 0x01) << t;
  }
  return reversed;
}

int Display::getWidthShape(const uint8_t *fig) const {
  for (int shift = 0; shift < 8; shift++) {
    for (int i = 0; i < 8; i++) {
      if ((pgm_read_byte(&fig[i]) << shift) & 0x80) {
        return 8 - shift;
      }
    }
  }
  return 4;
}

void Display::sliceShapeByCordY(const uint8_t *shape, int position) {
  if (position > 7) {
    position = 7;
  }
  if (position < 0) {
    position = 0;
  }

  const int setZeroPosition = 8 - getWidthShape(shape);
  for (int i = 0, r = 7; i < 8; i++, r--) {
    const uint8_t shapePosition = static_cast<uint8_t>(pgm_read_byte(&shape[i]) << setZeroPosition);
    displayBuffer[r] |= reverseChar((shapePosition & (0x01 << position)) >> position);
  }
}

const uint8_t *Display::getExtendedGlyph(unsigned int codepoint) const {
  switch (codepoint) {
    case 0x00A0: return s_0x20;
    case 0x00AB: return uni_00ab;
    case 0x00BB: return uni_00bb;
    case 0x00B0: return uni_00b0;
    case 0x2010: return s_0x2d;
    case 0x2011: return s_0x2d;
    case 0x2013: return uni_2013;
    case 0x2014: return s_0x2d;
    case 0x2018: return s_0x27;
    case 0x2019: return s_0x27;
    case 0x201C: return s_0x22;
    case 0x201D: return s_0x22;
    case 0x2026: return uni_2026;
    case 0x2212: return s_0x2d;
    default:
      return s_0x3f;
  }
}

const uint8_t *Display::glyphForChar(const char *text, unsigned int index, int &consumed) const {
  const uint8_t first = static_cast<uint8_t>(text[index]);
  if (first < 0x80) {
    consumed = 1;
    return getAsciiArray(first);
  }

  int length = 0;
  if (first >= 0xC2 && first <= 0xDF) {
    length = 2;
  } else if (first >= 0xE0 && first <= 0xEF) {
    length = 3;
  } else if (first >= 0xF0 && first <= 0xF4) {
    length = 4;
  }

  if (length == 0) {
    consumed = 1;
    return s_0x3f;
  }

  for (int i = 1; i < length; i++) {
    const uint8_t next = static_cast<uint8_t>(text[index + i]);
    if ((next & 0xC0) != 0x80) {
      consumed = 1;
      return s_0x3f;
    }
  }

  consumed = length;
  const uint8_t second = static_cast<uint8_t>(text[index + 1]);

  if (length == 2) {
    if (first >= 0xD0 && first <= 0xD3) {
      const unsigned short raw = (static_cast<unsigned short>(first) << 8) | second;
      return getCyrillicArray(raw);
    }
    const unsigned int codepoint = ((first & 0x1F) << 6) | (second & 0x3F);
    return getExtendedGlyph(codepoint);
  }

  if (length == 3) {
    const uint8_t third = static_cast<uint8_t>(text[index + 2]);
    const unsigned int codepoint = ((first & 0x0F) << 12) |
                                   ((second & 0x3F) << 6) |
                                   (third & 0x3F);
    return getExtendedGlyph(codepoint);
  }

  const uint8_t third = static_cast<uint8_t>(text[index + 2]);
  const uint8_t fourth = static_cast<uint8_t>(text[index + 3]);
  const unsigned int codepoint = ((first & 0x07) << 18) |
                                 ((second & 0x3F) << 12) |
                                 ((third & 0x3F) << 6) |
                                 (fourth & 0x3F);
  return getExtendedGlyph(codepoint);
}

bool Display::begin() {
  MATR::begin();
  const bool storageReady = memory_.begin();
  clearDisplay();
  showDisplay();

  _lastStepTime = millis();
  _charIndex = 0;
  _shiftCounter = 7;
  _w = 0;
  _glyph = nullptr;
  _glyphLoaded = false;
  _scrollingActive = false;
  _blankShown = true;
  return storageReady;
}

SaveResult Display::setMessage(const String &message) {
  const SaveResult result = memory_.save(message.c_str());
  if (result == SaveResult::Ok) {
    _scrollingActive = true;
  }
  return result;
}

void Display::pollSerial() {
  if (memory_.pollSerial()) {
    _scrollingActive = true;
  }
}

void Display::setScore(unsigned long stepInterval) {
  _stepInterval = stepInterval;
}

void Display::scrollLeftString() {
  if (_scrollingActive) {
    clearDisplay();
    showDisplay();

    _scrollingActive = false;
    _charIndex = 0;
    _shiftCounter = 7;
    _w = 0;
    _glyph = nullptr;
    _glyphLoaded = false;
    _blankShown = true;
    _lastStepTime = millis();
    return;
  }

  const char *text = memory_.data();

  if (text[0] == '\0') {
    if (!_blankShown) {
      clearDisplay();
      showDisplay();
      _blankShown = true;
    }
    return;
  }

  const unsigned long now = millis();
  if (now - _lastStepTime < _stepInterval) {
    return;
  }
  _lastStepTime = now;

  for (int i = 0; i < 8; i++) {
    displayBuffer[i] >>= 1;
  }

  if (!_glyphLoaded) {
    int consumed = 0;
    _glyph = glyphForChar(text, _charIndex, consumed);
    _charIndex += consumed;
    _w = 6 - getWidthShape(_glyph);
    _shiftCounter = 7;
    _glyphLoaded = true;
  }

  sliceShapeByCordY(_glyph, _shiftCounter);
  showDisplay();
  _blankShown = false;
  _shiftCounter--;

  if (_shiftCounter <= _w) {
    _glyphLoaded = false;
    if (text[_charIndex] == '\0') {
      _charIndex = 0;
    }
  }
}
