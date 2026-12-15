' ============================================================================
' game.inc - HYPERLANE's own globals (the engine's are in engine/globals.inc;
' none of these names may reuse one of those).
' ============================================================================

' ---- menu options (the engine's optStyle% and optMusic% are set from the menu too) ----
DIM optDetail%                  ' 0 low, 1 medium, 2 high draw distance (SetDetail)
DIM optDiff%                    ' 0 easy, 1 medium, 2 hard opponents (SetDifficulty)
DIM curTrk%, loadedTrk%, menuSel%

' ---- HUD: what is on the layer now, so it is redrawn only on change ----
DIM hudSpd$ LENGTH 16, hudTime$ LENGTH 16, hudPos$ LENGTH 16, hudMsg$ LENGTH 24
