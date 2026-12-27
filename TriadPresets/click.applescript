-- (the test) presses Install or Continue in Apple's Installer, and says what was there
tell application "System Events" to tell process "Installer"
	set frontmost to true
	set said to ""
	repeat with b in every button of window 1
		try
			set said to said & (name of b) & "=" & (enabled of b) & "; "
		end try
	end repeat
	if exists button "Install" of window 1 then
		click button "Install" of window 1
	else if exists button "Continue" of window 1 then
		click button "Continue" of window 1
	end if
	return said
end tell
