#pragma once
#include <pgmspace.h>

// Polish panel text, served as /strings.js to both pages. Must have the same keys as strings_en.h.
const char kStringsPl[] PROGMEM = R"JS(const T={
lang:'pl',locale:'pl-PL',
loading:'Wczytuję…',
save:'Zapisz',cancel:'Anuluj',remove:'Usuń',edit:'Edytuj',saved:'Zapisano.',
noConnection:'Brak odpowiedzi z urządzenia. Sprawdź, czy korzystasz z tej samej sieci Wi-Fi.',

portalTitle:'Połącz Ringo z Wi-Fi',
portalIntro:'Wybierz swoją sieć 2,4 GHz i podaj jej hasło.',
network:'Nazwa sieci',wifiPassword:'Hasło Wi-Fi',connect:'Połącz',
scanning:'Szukam sieci…',scanDone:'Wybierz sieć z listy lub wpisz nazwę.',
checking:'Sprawdzam hasło i połączenie… Może to potrwać do pół minuty.',
portalDoneTitle:'Połączono z Wi-Fi',
portalDone:'Hasło jest poprawne, sieć zapisana. Sieć Ringo-Setup zaraz się wyłączy, a telefon powinien wrócić do zwykłej sieci Wi-Fi. Za pół minuty otwórz w przeglądarce:',
portalLost:'Telefon stracił połączenie z Ringo-Setup. Sprawdź, czy za minutę działa http://ringo.local. Jeśli nie, połącz się z Ringo-Setup i spróbuj ponownie.',

setupTitle:'Ustaw hasło administratora',
setupIntro:'Co najmniej 10 znaków. Nie używaj hasła z innych miejsc: ruch w sieci lokalnej nie jest szyfrowany. Do czasu ustawienia hasła połączenia niczego nie uruchamiają.',
loginTitle:'Zaloguj się',password:'Hasło',remember:'Nie wylogowuj mnie przez 30 dni',repeatPassword:'Powtórz hasło',passwordsDiffer:'Hasła nie są takie same.',setPassword:'Ustaw hasło',login:'Zaloguj',logout:'Wyloguj',

tabNumbers:'Numery',tabCalls:'Połączenia',tabSip:'SIP',tabOutput:'Wyjście',tabSystem:'System',

number:'Numer telefonu',name:'Nazwa',expires:'Ważny do (włącznie, opcjonalnie)',
addNumber:'Dodaj numer',noNumbers:'Lista jest pusta. Dodaj pierwszy numer powyżej.',
until:'ważny do',expired:'wygasł',removeAsk:'Usunąć ten numer?',
anyCaller:'Dostęp dla wszystkich',anyCallerIntro:'Przez wybrany czas wyjście może uruchomić każdy, kto dzwoni z widocznego numeru. Restart urządzenia to kończy.',
anyCallerTime:'Czas trwania',anyCallerStart:'Włącz',anyCallerStop:'Wyłącz teraz',anyCallerLeft:'Włączony, pozostało min:',
hours1:'1 godzina',hours3:'3 godziny',hours6:'6 godzin',hours12:'12 godzin',

noCalls:'Nie było jeszcze połączeń.',callsIntro:'Ostatnie 20 połączeń.',
hiddenNumber:'Numer ukryty',panel:'Panel',addThis:'Dodaj ten numer',timeUnknown:'czas nieznany',
results:{triggered:'uruchomiono wyjście',any_caller:'uruchomiono wyjście, numer spoza listy, włączony dostęp dla wszystkich',
any_caller_expired:'uruchomiono wyjście, numer stracił ważność, włączony dostęp dla wszystkich',manual:'uruchomiono z panelu',locked:'pominięto, trwa blokada',
cancelled:'rozłączono przed czasem',unknown:'numer spoza listy',hidden:'odrzucono',
expired:'numer stracił ważność',output_disabled:'wyjście wyłączone',setup_required:'brak hasła administratora'},

sipServer:'Serwer',sipPort:'Port',sipUser:'Login',sipPass:'Hasło SIP',
sipPassSet:'Zapisane, wpisz nowe',sipPassEmpty:'Nie ustawiono',saveConnect:'Zapisz i połącz',
sipStates:{not_configured:'SIP: nie skonfigurowano',offline:'SIP: brak sieci',registering:'SIP: loguję…',
registered:'SIP: zalogowano',failed:'SIP: błąd'},
sipErrors:{auth_failed:'zły login lub hasło, kolejna próba za 5 minut',no_response:'serwer nie odpowiada',
dns_failed:'nie znaleziono serwera'},sipRejected:'serwer odmówił, kod',

deviceName:'Nazwa urządzenia',ringTime:'Minimalny czas dzwonienia (ms)',
ringHint:'Od 1000 do 15000. Kto rozłączy się wcześniej, niczego nie uruchomi.',
endMode:'Zakończenie połączenia',
endModes:{603:'Odrzuć (603)',480:'Niedostępny (480)',486:'Zajęty (486)',answer:'Odbierz i rozłącz (dzwoniący może zapłacić)'},
pulse:'Długość impulsu (ms)',pulseHint:'Od 200 do 3000.',
lockout:'Blokada po impulsie (ms)',lockoutHint:'Od 2000 do 30000. Przez ten czas po impulsie kolejne połączenia są od razu odrzucane.',
pin:'Pin wyjścia',level:'Stan aktywny',levels:{high:'Wysoki (rezystor do GND)',low:'Niski (rezystor do 3,3 V)'},
pinWarning:'Po zmianie pinu lub stanu aktywnego odłącz zasilanie i przełóż przewód oraz rezystor. Zmiana działa po restarcie.',
trigger:'Wyzwól teraz',triggerAsk:'Uruchomić wyjście teraz? Upewnij się, że to bezpieczne.',triggered:'Wysłano impuls.',

oldPassword:'Obecne hasło',newPassword:'Nowe hasło',changePassword:'Zmień hasło',
backup:'Kopia numerów',exportNumbers:'Pobierz plik',importNumbers:'Wczytaj plik',
importDone:'Wczytano numerów:',importFailed:'pominięto:',importBad:'To nie jest plik z numerami.',
update:'Aktualizacja oprogramowania',updateHint:'Plik firmware.bin. Nie odłączaj zasilania.',
updateSend:'Aktualizuj',updating:'Aktualizuję… Nie odłączaj zasilania.',
version:'Wgrana wersja:',versionModified:'+ niezatwierdzone zmiany',updated:'Zaktualizowano. Czekam, aż urządzenie uruchomi się ponownie…',
reboot:'Uruchom ponownie',rebooting:'Urządzenie uruchamia się ponownie…',
notBack:'Urządzenie nie odpowiada. Sprawdź jego zasilanie i Wi-Fi, potem odśwież stronę.',
rebootNeeded:'Część zmian zadziała po ponownym uruchomieniu.',
outputOff:'Wyjście jest wyłączone: nieprawidłowe ustawienia pinu.',
factory:'Ustawienia fabryczne',factoryHint:'Usuwa wszystko, łącznie z numerami, historią połączeń i Wi-Fi.',
factoryAsk:'Na pewno usunąć wszystkie ustawienia i numery?',
info:'Urządzenie',address:'Adres IP',signal:'Sygnał Wi-Fi',uptime:'Czas pracy (h)',memory:'Wolna pamięć (B)',
language:'Język',languages:{auto:'Taki jak w przeglądarce',pl:'Polski',en:'English'},

errors:{invalid_json:'Nieprawidłowe dane.',invalid_number:'Nieprawidłowy numer telefonu.',
invalid_name:'Nazwa jest za długa.',invalid_date:'Nieprawidłowa data.',list_full:'Lista jest pełna (100 numerów).',
not_found:'Nie znaleziono.',storage_failed:'Nie udało się zapisać w pamięci urządzenia.',
invalid_setting:'Nieprawidłowa wartość pola',invalid_duration:'Nieprawidłowy czas.',
weak_password:'Hasło musi mieć od 10 do 100 znaków.',wrong_password:'Złe hasło.',
too_many_attempts:'Za dużo błędnych prób. Odczekaj minutę.',unauthorized:'Sesja wygasła. Zaloguj się ponownie.',
already_set:'Hasło jest już ustawione.',locked:'Za szybko. Odczekaj chwilę.',
output_disabled:'Wyjście jest wyłączone.',update_failed:'Aktualizacja się nie udała. Działa poprzednia wersja.',
wifi_wrong_password:'Złe hasło Wi-Fi. Popraw je i spróbuj ponownie.',wifi_not_found:'Nie znaleziono tej sieci. Sprawdź nazwę i czy sieć działa w paśmie 2,4 GHz.',
wifi_failed:'Nie udało się połączyć. Sprawdź hasło i spróbuj ponownie.',invalid_wifi:'Podaj nazwę sieci i hasło (co najmniej 8 znaków).',pairing_active:'Trwa parowanie Wi-Fi.',
forbidden:'Otwórz panel pod adresem http://ringo.local lub adresem IP.'},errorOther:'Błąd:'
};)JS";
