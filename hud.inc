' ============================================================================
' hud.inc - race HUD on layer buffer L (colour 0 = see-through).
' The layer is composited over the display by the hardware, so it is only
' redrawn when a value changes. Text is drawn with background colour 0, so
' a new string erases the old one (fixed-width font, same field width).
' ============================================================================

SUB HudClear
  FRAMEBUFFER WRITE L
  CLS 0
  FRAMEBUFFER WRITE F
  hudSpd$ = ""
  hudTime$ = ""
  hudPos$ = ""
  hudMsg$ = ""
END SUB

SUB HudUpdate
  LOCAL s$, t$, p$, m$, l%
  s$ = STR$(INT(pSpd! * spdKmh!), 3) + " KM/H"
  IF raceState% = RS_DONE% THEN
    t$ = FmtTime$(pFin!)
  ELSE
    t$ = FmtTime$(raceT!)
  END IF
  l% = MAX(1, MIN(trackLaps%, pLap%))
  p$ = "P" + STR$(pPlace%) + " L" + STR$(l%) + "/" + STR$(trackLaps%)
  IF msgT! > 0 THEN m$ = msg$ ELSE m$ = ""
  IF pBoost! > 0 AND m$ = "" THEN m$ = "BOOST"
  IF s$ = hudSpd$ AND t$ = hudTime$ AND p$ = hudPos$ AND m$ = hudMsg$ THEN EXIT SUB
  FRAMEBUFFER WRITE L
  IF s$ <> hudSpd$ THEN TEXT 4, 3, s$, "LT", 1, 1, kHud%, 0
  IF t$ <> hudTime$ THEN TEXT HW%, 3, " " + t$ + " ", "CT", 1, 1, kHud%, 0
  IF p$ <> hudPos$ THEN TEXT SW% - 4, 3, " " + p$, "RT", 1, 1, kHudHi%, 0
  IF m$ <> hudMsg$ THEN
    BOX 0, 70, SW%, 44, 0, 0, 0
    IF m$ <> "" THEN TEXT HW%, 92, m$, "CM", 1, 3, kHudHi%, 0
  END IF
  FRAMEBUFFER WRITE F
  hudSpd$ = s$
  hudTime$ = t$
  hudPos$ = p$
  hudMsg$ = m$
END SUB
