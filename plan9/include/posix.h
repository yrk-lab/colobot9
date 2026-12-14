// POSIX calls the game makes that Plan 9's libc lacks or spells
// otherwise (plan9/posix.cpp); put in front of every file.
#pragma once

int putenv(char* nameval);	// C++ linkage: libc's putenv takes two
