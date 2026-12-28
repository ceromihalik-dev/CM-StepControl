package main

// Die per USB erreichbare Board-ID enthält keine Information über den
// angeschlossenen Treiber. Die Trennung muss der Bediener bestätigen.
func canInstall(running bool, port string, profile driver, detached bool) bool {
	return !running && comName.MatchString(port) && profile.valid() && detached
}

func canReset(running bool, port string) bool {
	return !running && comName.MatchString(port)
}

// Für den Werksreset gilt die ULN2003-Ausnahme der Installation nie. Weder
// das Profil noch die zugehörige Bestätigung fließen in diesen Auftrag ein.
func resetRequest(running bool, port string, backup, slow bool, ask func(string) bool) (job, bool) {
	if !canReset(running, port) {
		return job{}, false
	}
	detached := "Werksreset vorbereiten  ·  " + port + "\r\n\r\n" +
		"Vor dem Umstecken USB und alle Netzteile trennen. Auch beim ULN2003 alle externen Leitungen abziehen. Danach nur den NodeMCU per USB anschließen.\r\n\r\n" +
		"Ist an " + port + " nur der NodeMCU per USB angeschlossen, ohne Motortreiber, Licht, IR-Platine oder weitere Leitungen?"
	if !ask(detached) {
		return job{}, false
	}
	prompt := "Werkseinstellungen für CM StepControl an " + port + "\r\n\r\n" +
		"Alle persönlichen Einstellungen auf dem Gerät werden gelöscht, einschließlich WLAN-Zugangsdaten, Treiberprofil, Übersetzung, Zeitplänen, Lichtwerten und eigenen IR-Codes.\r\n\r\n" +
		"Die installierte Firmware bleibt erhalten. Der Reset unterstützt die Originalversionen 1.8.0, 1.9.0, 1.10.0, 1.10.1, 1.10.2, 1.10.3 und " + setupVersion + ". Danach musst du das Treiberprofil neu wählen.\r\n\r\n"
	if backup {
		prompt += "Zuvor wird eine vollständige Sicherung (4 MB) auf diesem PC gespeichert. Sie kann Passwörter enthalten. Bitte vertraulich aufbewahren."
		if slow {
			prompt += " Bei 115200 Baud dauert die Sicherung mindestens 6 Minuten."
		}
	} else {
		prompt += "Du hast die Sicherung abgewählt. Für die Prüfung liest das Setup nur den Firmwarebereich aus. Es legt keine neue Sicherung an."
	}
	if !ask(prompt + "\r\n\r\nUSB bis zum Ende der Prüfung angeschlossen lassen. Einstellungen jetzt löschen?") {
		return job{}, false
	}
	return job{port: port, profile: unselected, reset: true, backup: backup, slow: slow}, true
}
