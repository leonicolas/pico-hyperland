' ============================================================================
' HYPERLANE - a pseudo-3D hover racer for the Pico Computer 3 (PicoMitePC3)
'
' Copy the game files (with engine/) to a folder on the SD card, then:
'   CHDIR "hyperlane" : CMM2 RUN "racer.bas"
' (CMM2 RUN expands the #INCLUDE lines; plain RUN does not.)
' Needs OPTION RESOLUTION 640x480 (the default) for MODE 2 = 320x240x16.
' ============================================================================
OPTION EXPLICIT
OPTION DEFAULT NONE

' the race engine (a git submodule in engine/), in this order
#INCLUDE "engine/globals.inc"
#INCLUDE "engine/util.inc"
#INCLUDE "engine/palette.inc"
#INCLUDE "engine/shapes.inc"
#INCLUDE "engine/track.inc"
#INCLUDE "engine/bg.inc"
#INCLUDE "engine/render.inc"
#INCLUDE "engine/fast.inc"
#INCLUDE "engine/input.inc"
#INCLUDE "engine/physics.inc"
#INCLUDE "engine/ai.inc"
#INCLUDE "engine/race.inc"
#INCLUDE "engine/audio.inc"
#INCLUDE "engine/core.inc"
' the game
#INCLUDE "game.inc"
#INCLUDE "hud.inc"
#INCLUDE "menu.inc"

Main
END

SUB Main
  EngineInit "shapes.dat"
  musicFile$ = "music/racer.mod"
  sfxFile$ = "music/sfx.mod"
  ScanTracks "tracks"
  optDetail% = 1
  optDiff% = 1
  SetDetail
  SetDifficulty
  curTrk% = 0
  loadedTrk% = -1
  menuSel% = 0
  DO
    IF MenuMain%() = 0 THEN EXIT DO
    IF PlayRace%() THEN ShowResults
    AudioStop
    RaceSetup
  LOOP
  EngineClose
  PRINT "Thanks for playing HYPERLANE."
END SUB

' One race. Returns 1 if it ended normally (show results), 0 if abandoned.
FUNCTION PlayRace%()
  LOCAL t0!, t1!, dt!
  IF loadedTrk% <> curTrk% THEN LoadSelected
  RaceSetup
  HudClear
  AudioStart
  PlayRace% = 1
  t0! = TIMER
  DO
    t1! = TIMER
    dt! = MIN(0.1, (t1! - t0!) / 1000)
    t0! = t1!
    ReadInput
    IF inPauseP% AND raceState% <> RS_DONE% THEN
      IF PauseMenu%() THEN
        PlayRace% = 0
        EXIT FUNCTION
      END IF
      t0! = TIMER
    END IF
    IF raceState% = RS_DONE% THEN
      IF doneT! > 5 OR inOKP% THEN EXIT FUNCTION
    END IF
    EngineStep dt!
    HudUpdate
  LOOP
END FUNCTION
