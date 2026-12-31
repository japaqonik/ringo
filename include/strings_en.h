#pragma once
#include <pgmspace.h>

// English panel text. Must have the same keys as strings_pl.h.
const char kStringsEn[] PROGMEM = R"JS(const T={
lang:'en',locale:'en-GB',
loading:'Loading…',
save:'Save',cancel:'Cancel',remove:'Delete',edit:'Edit',saved:'Saved.',
noConnection:'The device is not responding. Check that you are on the same Wi-Fi network.',

portalTitle:'Connect Ringo to Wi-Fi',
portalIntro:'Choose your 2.4 GHz network and enter its password.',
network:'Network name',wifiPassword:'Wi-Fi password',connect:'Connect',
scanning:'Looking for networks…',scanDone:'Choose a network from the list or type its name.',
checking:'Checking the password and the connection… This can take up to half a minute.',
portalDoneTitle:'Connected to Wi-Fi',
portalDone:'The password is correct and the network is saved. The Ringo-Setup network will now turn off and your phone should return to its usual Wi-Fi. In half a minute, open this address in a browser:',
portalLost:'The phone lost its connection to Ringo-Setup. In a minute, check whether http://ringo.local works. If not, join Ringo-Setup and try again.',

setupTitle:'Set the admin password',
setupIntro:'At least 10 characters. Do not reuse a password from elsewhere: traffic on the local network is not encrypted. Until the password is set, calls trigger nothing.',
loginTitle:'Sign in',password:'Password',remember:'Keep me signed in for 30 days',repeatPassword:'Repeat the password',passwordsDiffer:'The passwords do not match.',setPassword:'Set password',login:'Sign in',logout:'Sign out',

tabNumbers:'Numbers',tabCalls:'Calls',tabSip:'SIP',tabOutput:'Output',tabSystem:'System',

number:'Phone number',name:'Name',expires:'Valid until (inclusive, optional)',
addNumber:'Add a number',noNumbers:'The list is empty. Add the first number above.',
until:'valid until',expired:'expired',removeAsk:'Delete this number?',
anyCaller:'Access for everyone',anyCallerIntro:'For the chosen time, anyone calling from a visible number can trigger the output. Restarting the device ends it.',
anyCallerTime:'Duration',anyCallerStart:'Turn on',anyCallerStop:'Turn off now',anyCallerLeft:'On, minutes left:',
hours1:'1 hour',hours3:'3 hours',hours6:'6 hours',hours12:'12 hours',

noCalls:'No calls yet.',callsIntro:'The last 20 calls.',
hiddenNumber:'Hidden number',panel:'Panel',addThis:'Add this number',timeUnknown:'time unknown',
results:{triggered:'output triggered',any_caller:'output triggered, not on the list, access for everyone was on',
any_caller_expired:'output triggered, number expired, access for everyone was on',manual:'triggered from the panel',locked:'skipped, output locked',
cancelled:'hung up too early',unknown:'not on the list',hidden:'rejected',
expired:'number expired',output_disabled:'output disabled',setup_required:'no admin password'},

sipServer:'Server',sipPort:'Port',sipUser:'User name',sipPass:'SIP password',
sipPassSet:'Saved, type to replace',sipPassEmpty:'Not set',saveConnect:'Save and connect',
sipStates:{not_configured:'SIP: not configured',offline:'SIP: no network',registering:'SIP: signing in…',
registered:'SIP: signed in',failed:'SIP: error'},
sipErrors:{auth_failed:'wrong user name or password, next attempt in 5 minutes',no_response:'the server is not responding',
dns_failed:'server not found'},sipRejected:'the server refused, code',

deviceName:'Device name',ringTime:'Minimum ring time (ms)',
ringHint:'1000 to 15000. Callers who hang up earlier trigger nothing.',
endMode:'How calls end',
endModes:{603:'Decline (603)',480:'Unavailable (480)',486:'Busy (486)',answer:'Answer and hang up (the caller may pay)'},
pulse:'Pulse length (ms)',pulseHint:'200 to 3000.',
lockout:'Lockout after a pulse (ms)',lockoutHint:'2000 to 30000. For this long after a pulse, further calls are rejected at once.',
pin:'Output pin',level:'Active level',levels:{high:'High (resistor to GND)',low:'Low (resistor to 3.3 V)'},
pinWarning:'After changing the pin or the active level, disconnect the power and move the wire and the resistor. The change takes effect after a restart.',
trigger:'Trigger now',triggerAsk:'Trigger the output now? Make sure it is safe.',triggered:'Pulse sent.',

oldPassword:'Current password',newPassword:'New password',changePassword:'Change password',
backup:'Numbers backup',exportNumbers:'Download file',importNumbers:'Load file',
importDone:'Numbers loaded:',importFailed:'skipped:',importBad:'This is not a numbers file.',
update:'Firmware update',updateHint:'The firmware.bin file. Do not disconnect the power.',
updateSend:'Update',updating:'Updating… Do not disconnect the power.',
version:'Installed version:',versionModified:'+ uncommitted changes',updated:'Updated. Waiting for the device to restart…',
reboot:'Restart',rebooting:'The device is restarting…',
notBack:'The device is not responding. Check its power and Wi-Fi, then reload the page.',
rebootNeeded:'Some changes take effect after a restart.',
outputOff:'The output is disabled: invalid pin settings.',
factory:'Factory reset',factoryHint:'Deletes everything, including numbers, call history and Wi-Fi.',
factoryAsk:'Really delete all settings and numbers?',
info:'Device',address:'IP address',signal:'Wi-Fi signal',uptime:'Uptime (h)',memory:'Free memory (B)',
language:'Language',languages:{auto:'Same as the browser',pl:'Polski',en:'English'},

errors:{invalid_json:'Invalid data.',invalid_number:'Invalid phone number.',
invalid_name:'The name is too long.',invalid_date:'Invalid date.',list_full:'The list is full (100 numbers).',
not_found:'Not found.',storage_failed:'Could not save to the device memory.',
invalid_setting:'Invalid value in field',invalid_duration:'Invalid duration.',
weak_password:'The password must have 10 to 100 characters.',wrong_password:'Wrong password.',
too_many_attempts:'Too many failed attempts. Wait a minute.',unauthorized:'The session has expired. Sign in again.',
already_set:'The password is already set.',locked:'Too soon. Wait a moment.',
output_disabled:'The output is disabled.',update_failed:'The update failed. The previous version is still running.',
wifi_wrong_password:'Wrong Wi-Fi password. Correct it and try again.',wifi_not_found:'Network not found. Check the name and that the network uses the 2.4 GHz band.',
wifi_failed:'Could not connect. Check the password and try again.',invalid_wifi:'Enter the network name and a password (at least 8 characters).',pairing_active:'Wi-Fi pairing is in progress.',
forbidden:'Open the panel at http://ringo.local or at its IP address.'},errorOther:'Error:'
};)JS";
