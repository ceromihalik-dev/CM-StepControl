package main

// Die per USB erreichbare Board-ID enthält keine Information über den
// angeschlossenen Treiber. Die Trennung muss der Bediener bestätigen.
func canInstall(running bool, port string, profile driver, detached bool) bool {
	return !running && comName.MatchString(port) && profile.valid() && detached
}
