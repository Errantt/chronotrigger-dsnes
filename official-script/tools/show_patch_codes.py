"""The letters of the SNES font and the codes for names, for the checkers."""
CH = {**{0xA0+i: chr(65+i) for i in range(26)}, **{0xBA+i: chr(97+i) for i in range(26)}, **{0xD4+i: str(i) for i in range(10)},
      **dict(zip(range(0xDE, 0xF5), "!?/“”:&()'.,=-+%♪ ♥…∞#—"))}
WHO = dict(zip(range(0x13, 0x21), "Crono Marle Lucca Robo Frog Ayla Magus Crono (1st) (2nd) (3rd) Nadia (item) Epoch".split()))
