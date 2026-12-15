#pragma once

#include "MATR.h"
#include "MemHandler.h"

class Display : public MATR {
public:
  using MATR::MATR;

  bool begin();
  SaveResult setMessage(const String &message);
  const char *currentMessage() const { return memory_.data(); }
  void pollSerial();
  void setScore(unsigned long stepInterval);
  void scrollLeftString();

protected:
  uint8_t reverseChar(uint8_t ch) const;
  const uint8_t *getAsciiArray(uint8_t ch) const;
  const uint8_t *getCyrillicArray(unsigned short ch) const;
  const uint8_t *getExtendedGlyph(unsigned int codepoint) const;
  int getWidthShape(const uint8_t *fig) const;
  void sliceShapeByCordY(const uint8_t *shape, int position);

private:
  const uint8_t *glyphForChar(const char *text, unsigned int index, int &consumed) const;

  Memory memory_;

  unsigned long _lastStepTime = 0;
  unsigned long _stepInterval = 100;
  unsigned int _charIndex = 0;
  int _shiftCounter = 7;
  int _w = 0;
  const uint8_t *_glyph = nullptr;
  bool _glyphLoaded = false;
  bool _scrollingActive = false;
  bool _blankShown = true;
};
