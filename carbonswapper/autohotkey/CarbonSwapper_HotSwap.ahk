; CarbonSwapper - Hot-Swap veloce (AutoHotkey v2)  [BOZZA: da calibrare sullo schermo di Marco]
; Uso: passa il mouse sopra la clip da sostituire e premi F8.
; Lo script: tasto destro -> Manage Sample File -> Hot-Swap -> poi la riga SUBITO SOTTO
; l'originale nel browser (il campione "_CS") -> Invio.
; Non scrive, non cancella e non sposta nessun file: simula solo i clic.
; I menu di Live si aprono sul cursore, quindi gli spostamenti sono relativi al clic.
; Calibrazione: premi F9 col mouse sulla clip, poi aggiusta i valori qui sotto.

#Requires AutoHotkey v2.0
#HotIf WinActive("ahk_exe Ableton Live 11 Suite.exe") or WinActive("ahk_exe Ableton Live 12 Suite.exe") or WinActive("ahk_class Ableton Live Window Class")

MENU_MANAGE_DX := 60     ; dal punto del clic: voce "Manage Sample File" (px a destra)
MENU_MANAGE_DY := 150    ; ... (px in basso)
SUB_HOTSWAP_DX := 220    ; sottomenu: voce "Hot-Swap" rispetto al punto della voce Manage
SUB_HOTSWAP_DY := 0
WAIT_MS := 250

F8:: {
    CoordMode "Mouse", "Screen"
    MouseGetPos &x, &y
    Click "Right"
    Sleep WAIT_MS
    mx := x + MENU_MANAGE_DX, my := y + MENU_MANAGE_DY
    MouseMove mx, my, 2
    Sleep WAIT_MS
    Click mx + SUB_HOTSWAP_DX, my + SUB_HOTSWAP_DY
    Sleep 600
    Send "{Down}"            ; browser aperto sull'originale: il file _CS e' la riga dopo
    Sleep 150
    Send "{Enter}"
}

F9:: {   ; calibrazione: mostra la posizione del mouse
    CoordMode "Mouse", "Screen"
    MouseGetPos &x, &y
    ToolTip "x=" x " y=" y, x + 20, y + 20
    SetTimer () => ToolTip(), -2500
}
