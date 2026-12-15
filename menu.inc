' ============================================================================
' menu.inc - title/options menu (over a live view of the selected track),
' pause screen and race results.
' ============================================================================

CONST MENU_N% = 7

' Returns 1 to start a race, 0 to quit.
FUNCTION MenuMain%()
  LOCAL redraw%, d%
  HudClear
  IF loadedTrk% <> curTrk% THEN LoadSelected
  redraw% = 1
  DO
    ReadInput
    d% = inRightP% - inLeftP%
    IF inUpP% THEN
      menuSel% = (menuSel% + MENU_N% - 1) MOD MENU_N%
      redraw% = 1
    END IF
    IF inDownP% THEN
      menuSel% = (menuSel% + 1) MOD MENU_N%
      redraw% = 1
    END IF
    IF d% <> 0 THEN
      SELECT CASE menuSel%
        CASE 1
          curTrk% = (curTrk% + nTrk% + d%) MOD nTrk%
          LoadSelected
        CASE 2
          optDiff% = MAX(0, MIN(2, optDiff% + d%))
          SetDifficulty
        CASE 3
          optStyle% = (optStyle% + 3 + d%) MOD 3
          PalApply
          BuildAtlas
        CASE 4
          optDetail% = MAX(0, MIN(2, optDetail% + d%))
          SetDetail
        CASE 5
          optMusic% = 1 - optMusic%
      END SELECT
      redraw% = 1
    END IF
    IF inOKP% THEN
      IF menuSel% = 0 THEN
        MenuMain% = 1
        EXIT FUNCTION
      ELSEIF menuSel% = MENU_N% - 1 THEN
        MenuMain% = 0
        EXIT FUNCTION
      END IF
    END IF
    IF redraw% THEN
      DrawMenu
      redraw% = 0
    END IF
    PAUSE 20
  LOOP
END FUNCTION

' Load the selected track, build its backdrop and park the camera on the grid.
SUB LoadSelected
  FRAMEBUFFER WRITE F
  CLS kMenuBg%
  TEXT HW%, HH%, "LOADING...", "CM", 1, 2, kMenuHi%, kMenuBg%
  FRAMEBUFFER COPY F, N
  UseTrack trkFile$(curTrk%)
  loadedTrk% = curTrk%
END SUB

SUB SetDetail
  SELECT CASE optDetail%
    CASE 0
      dd% = 40
    CASE 1
      dd% = 60
    CASE ELSE
      dd% = 80
  END SELECT
  dd% = MIN(dd%, MAX_DD%)
END SUB

' Opponent pace for EASY / MEDIUM / HARD.
SUB SetDifficulty
  SELECT CASE optDiff%
    CASE 0
      aiMin! = 0.88
      aiRng! = 0.08
      aiCurve! = 0.022
      aiAhead! = 0.93
      aiBehind! = 1.10
      aiAcc! = 0.85
    CASE 1
      aiMin! = 0.97
      aiRng! = 0.09
      aiCurve! = 0.014
      aiAhead! = 0.97
      aiBehind! = 1.12
      aiAcc! = 1.0
    CASE ELSE
      aiMin! = 1.02
      aiRng! = 0.08
      aiCurve! = 0.009
      aiAhead! = 1.0
      aiBehind! = 1.15
      aiAcc! = 1.15
  END SELECT
END SUB

SUB DrawMenu
  LOCAL i%, y%, c%, v$, l$
  RenderScene
  TEXT HW%, 26, "HYPERLANE", "CM", 1, 3, kMenuHi%, -1
  BOX 40, 52, 240, 24 + MENU_N% * 20, 1, kHudDim%, kMenuBg%
  FOR i% = 0 TO MENU_N% - 1
    y% = 66 + i% * 20
    SELECT CASE i%
      CASE 0
        l$ = "START RACE"
        v$ = ""
      CASE 1
        l$ = "TRACK"
        v$ = trkName$(curTrk%)
      CASE 2
        l$ = "DIFFICULTY"
        v$ = FIELD$("EASY,MEDIUM,HARD", optDiff% + 1, ",")
      CASE 3
        l$ = "STYLE"
        v$ = FIELD$("COLOUR,RETRO MONO,BLACK & WHITE", optStyle% + 1, ",")
      CASE 4
        l$ = "DETAIL"
        v$ = FIELD$("LOW,MEDIUM,HIGH", optDetail% + 1, ",")
      CASE 5
        l$ = "MUSIC"
        IF optMusic% THEN v$ = "ON" ELSE v$ = "OFF"
      CASE 6
        l$ = "QUIT"
        v$ = ""
    END SELECT
    IF i% = menuSel% THEN c% = kMenuHi% ELSE c% = kHud%
    IF v$ = "" THEN
      TEXT HW%, y%, l$, "CM", 1, 1, c%, -1
    ELSE
      TEXT 52, y%, l$, "LM", 1, 1, c%, -1
      IF i% = menuSel% THEN v$ = "< " + v$ + " >"
      TEXT 268, y%, LEFT$(v$, 22), "RM", 1, 1, c%, -1
    END IF
  NEXT i%
  TEXT HW%, SH% - 10, "ARROWS/D-PAD  ENTER/A", "CM", 1, 1, kHudDim%, -1
  FRAMEBUFFER COPY F, N
END SUB

' Pause screen. Returns 1 if the player chose to quit the race.
FUNCTION PauseMenu%()
  BOX 70, 90, 180, 60, 1, kHudDim%, kMenuBg%
  TEXT HW%, 105, "PAUSED", "CM", 1, 2, kMenuHi%, -1
  TEXT HW%, 132, "ENTER RESUME  ESC QUIT", "CM", 1, 1, kHud%, -1
  FRAMEBUFFER COPY F, N
  IF audOn% THEN PLAY PAUSE
  DO
    ReadInput
    PAUSE 20
  LOOP UNTIL inOKP% OR inBackP% OR inPauseP%
  IF audOn% THEN PLAY RESUME
  PauseMenu% = inBackP%
END FUNCTION

SUB ShowResults
  LOCAL i%, j%, y%, done%, c%, t$, nm$
  IF pFin! > 0 THEN EstimateFinish
  SortResults
  HudClear
  RenderScene
  BOX 30, 20, 260, 200, 1, kHudDim%, kMenuBg%
  TEXT HW%, 36, "RESULTS", "CM", 1, 2, kMenuHi%, -1
  y% = 62
  done% = 0
  ' merge the player into the opponents' finishing order
  FOR i% = 0 TO nCar%
    j% = 0
    IF done% = 0 THEN
      IF i% = nCar% THEN
        j% = -1
      ELSEIF PlayerBefore%(i%) THEN
        j% = -1
      END IF
      IF j% = -1 THEN done% = 1
    END IF
    IF j% = -1 THEN
      nm$ = "YOU"
      IF pFin! > 0 THEN t$ = FmtTime$(pFin!) ELSE t$ = "--"
      c% = kMenuHi%
    ELSE
      j% = carOrd%(i% - done%)
      nm$ = FIELD$("VEGA,ORION,LYRA,NOVA,RIGEL,ATLAS,CYGNUS", j% + 1, ",")
      IF cFin!(j%) > 0 THEN t$ = FmtTime$(cFin!(j%)) ELSE t$ = "--"
      c% = kHud%
    END IF
    TEXT 50, y%, Ordinal$(i% + 1), "LT", 1, 1, c%, -1
    TEXT 100, y%, nm$, "LT", 1, 1, c%, -1
    TEXT 270, y%, t$, "RT", 1, 1, c%, -1
    INC y%, 16
  NEXT i%
  IF bestLap! > 0 THEN TEXT HW%, 186, "BEST LAP " + FmtTime$(bestLap!), "CM", 1, 1, kHudHi%, -1
  TEXT HW%, 206, "PRESS ENTER", "CM", 1, 1, kHudDim%, -1
  FRAMEBUFFER COPY F, N
  DO
    ReadInput
    PAUSE 20
  LOOP UNTIL inOKP% OR inBackP%
END SUB

' Does the player finish ahead of the opponent at finishing-order slot i?
FUNCTION PlayerBefore%(i%)
  LOCAL c%
  c% = carOrd%(i%)
  IF pFin! = 0 THEN
    PlayerBefore% = cFin!(c%) = 0 AND pLap% * trackLen! + pZ! > cLap%(c%) * trackLen! + cZ!(c%)
  ELSE
    PlayerBefore% = cFin!(c%) = 0 OR pFin! <= cFin!(c%)
  END IF
END FUNCTION
