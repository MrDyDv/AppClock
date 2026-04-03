// библиотеки
#include "timer2Minim.h"
#include <GyverButton.h>
#include <Wire.h>
#include <RTClib.h>
#include <EEPROM.h>
RTC_DS3231 rtc;
// таймеры
timerMinim dotTimer(500);                // полсекундный таймер для часов
timerMinim dotBrightTimer(DOT_TIMER);    // таймер шага яркости точки
timerMinim backlBrightTimer(30);         // таймер шага яркости подсветки
timerMinim almTimer((long)ALM_TIMEOUT * 1000);
timerMinim flipTimer(FLIP_SPEED[FLIP_EFFECT]);
timerMinim glitchTimer(1000);
timerMinim blinkTimer(500);
// кнопки
GButton btnSet(BTN1, HIGH_PULL, NORM_OPEN);
GButton btnL(BTN2, HIGH_PULL, NORM_OPEN);
GButton btnR(BTN3, HIGH_PULL, NORM_OPEN);
// переменные
volatile int8_t indiDimm[4];      // величина диммирования (0-24)
volatile int8_t indiCounter[4];   // счётчик каждого индикатора (0-24)
volatile int8_t indiDigits[4];    // цифры, которые должны показать индикаторы (0-10)
volatile int8_t curIndi;          // текущий индикатор (0-3)
boolean dotFlag;
int8_t hrs, mins, secs;
int8_t alm_hrs, alm_mins;
int8_t mode = 0;    // 0 часы, 1 температура, 2 настройка будильника, 3 настройка часов, 4 аларм
boolean changeFlag;
boolean blinkFlag;
byte indiMaxBright = INDI_BRIGHT, dotMaxBright = DOT_BRIGHT, backlMaxBright = BACKL_BRIGHT;
boolean alm_flag;
boolean dotBrightFlag, dotBrightDirection, backlBrightFlag, backlBrightDirection, indiBrightDirection;
int dotBrightCounter, backlBrightCounter, indiBrightCounter;
byte dotBrightStep;
boolean newTimeFlag;
boolean flipIndics[4];
byte newTime[4];
boolean flipInit;
byte startCathode[4], endCathode[4];
byte glitchCounter, glitchMax, glitchIndic;
boolean glitchFlag, indiState;
byte curMode = 0;
boolean currentDigit = false;
int8_t changeHrs, changeMins;
boolean lampState = false;
boolean anodeStates[] = {1, 1, 1, 1};
byte currentLamp, flipEffectStages;
bool trainLeaving;
const uint8_t CRTgamma[256] PROGMEM = {
0,    0,    1,    1,    1,    1,    1,    1,
1,    1,    1,    1,    1,    1,    1,    1,
2,    2,    2,    2,    2,    2,    2,    2,
3,    3,    3,    3,    3,    3,    4,    4,
4,    4,    4,    5,    5,    5,    5,    6,
6,    6,    7,    7,    7,    8,    8,    8,
9,    9,    9,    10,   10,   10,   11,   11,
12,   12,   12,   13,   13,   14,   14,   15,
15,   16,   16,   17,   17,   18,   18,   19,
19,   20,   20,   21,   22,   22,   23,   23,
24,   25,   25,   26,   26,   27,   28,   28,
29,   30,   30,   31,   32,   33,   33,   34,
35,   35,   36,   37,   38,   39,   39,   40,
41,   42,   43,   43,   44,   45,   46,   47,
48,   49,   49,   50,   51,   52,   53,   54,
55,   56,   57,   58,   59,   60,   61,   62,
63,   64,   65,   66,   67,   68,   69,   70,
71,   72,   73,   74,   75,   76,   77,   79,
80,   81,   82,   83,   84,   85,   87,   88,
89,   90,   91,   93,   94,   95,   96,   98,
99,   100,  101,  103,  104,  105,  107,  108,
109,  110,  112,  113,  115,  116,  117,  119,
120,  121,  123,  124,  126,  127,  129,  130,
131,  133,  134,  136,  137,  139,  140,  142,
143,  145,  146,  148,  149,  151,  153,  154,
156,  157,  159,  161,  162,  164,  165,  167,
169,  170,  172,  174,  175,  177,  179,  180,
182,  184,  186,  187,  189,  191,  193,  194,
196,  198,  200,  202,  203,  205,  207,  209,
211,  213,  214,  216,  218,  220,  222,  224,
226,  228,  230,  232,  233,  235,  237,  239,
241,  243,  245,  247,  249,  251,  253,  255,
};
byte getPWM_CRT(byte val) {
return pgm_read_byte(&(CRTgamma[val]));
}
// быстрый digitalWrite
void setPin(uint8_t pin, uint8_t x) {
switch (pin) { // откл pwm
case 3:  // 2B
bitClear(TCCR2A, COM2B1);
break;
case 5: // 0B
bitClear(TCCR0A, COM0B1);
break;
case 6: // 0A
bitClear(TCCR0A, COM0A1);
break;
case 9: // 1A
bitClear(TCCR1A, COM1A1);
break;
case 10: // 1B
bitClear(TCCR1A, COM1B1);
break;
case 11: // 2A
bitClear(TCCR2A, COM2A1);
break;
}
if (pin < 8) bitWrite(PORTD, pin, x);
else if (pin < 14) bitWrite(PORTB, (pin - 8), x);
else if (pin < 20) bitWrite(PORTC, (pin - 14), x);
else return;
}
// быстрый analogWrite
void setPWM(uint8_t pin, uint16_t duty) {
if (duty == 0) setPin(pin, LOW);
else {
switch (pin) {
case 5:
bitSet(TCCR0A, COM0B1);
OCR0B = duty;
break;
case 6:
bitSet(TCCR0A, COM0A1);
OCR0A = duty;
break;
case 10:
bitSet(TCCR1A, COM1B1);
OCR1B = duty;
break;
case 9:
bitSet(TCCR1A, COM1A1);
OCR1A = duty;
break;
case 3:
bitSet(TCCR2A, COM2B1);
OCR2B = duty;
break;
case 11:
bitSet(TCCR2A, COM2A1);
OCR2A = duty;
break;
default:
break;
}
}
}
void setup() {
//Serial.begin(9600);
// случайное зерно для генератора случайных чисел
randomSeed(analogRead(6) + analogRead(7));
// настройка пинов на выход
pinMode(DECODER0, OUTPUT);
pinMode(DECODER1, OUTPUT);
pinMode(DECODER2, OUTPUT);
pinMode(DECODER3, OUTPUT);
pinMode(KEY0, OUTPUT);
pinMode(KEY1, OUTPUT);
pinMode(KEY2, OUTPUT);
pinMode(KEY3, OUTPUT);
pinMode(PIEZO, OUTPUT);
pinMode(GEN, OUTPUT);
pinMode(DOT, OUTPUT);
pinMode(BACKL, OUTPUT);
// задаем частоту ШИМ на 9 и 10 выводах 31 кГц
TCCR1B = TCCR1B & 0b11111000 | 1;    // ставим делитель 1
// включаем ШИМ
setPWM(9, DUTY);
// перенастраиваем частоту ШИМ на пинах 3 и 11 на 7.8 кГц и разрешаем прерывания COMPA
TCCR2B = (TCCR2B & B11111000) | 2;    // делитель 8
TCCR2A |= (1 << WGM21);   // включить CTC режим для COMPA
TIMSK2 |= (1 << OCIE2A);  // включить прерывания по совпадению COMPA
  // ---------- RTC -----------
rtc.begin();
if (rtc.lostPower()) {
rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
}
DateTime now = rtc.now();
secs = now.second();
mins = now.minute();
hrs = now.hour();
// EEPROM
if (EEPROM.read(1023) != 100) {   // первый запуск
EEPROM.put(1023, 100);
EEPROM.put(0, FLIP_EFFECT);
EEPROM.put(1, BACKL_MODE);
EEPROM.put(2, GLITCH_ALLOWED);
}
EEPROM.get(0, FLIP_EFFECT);
EEPROM.get(1, BACKL_MODE);
EEPROM.get(2, GLITCH_ALLOWED);
/*if (EEPROM.read(100) != 66) {   // проверка на первый запуск. 66 от балды
EEPROM.write(100, 66);
EEPROM.write(0, 0);     // часы будильника
EEPROM.write(1, 0);     // минуты будильника
}
alm_hrs = EEPROM.read(0);
alm_mins = EEPROM.read(1);*/
sendTime(hrs, mins);  // отправить время на индикаторы
changeBright();       // изменить яркость согласно времени суток
// установить яркость на индикаторы
for (byte i = 0; i < 4; i++)
indiDimm[i] = indiMaxBright;
// расчёт шага яркости точки
dotBrightStep = ceil((float)dotMaxBright * 2 / DOT_TIME * DOT_TIMER);
if (dotBrightStep == 0) dotBrightStep = 1;
// дыхание подсветки
if (backlMaxBright > 0)
backlBrightTimer.setInterval((float)BACKL_STEP / backlMaxBright / 2 * BACKL_TIME);
// стартовый период глюков
glitchTimer.setInterval(random(GLITCH_MIN * 1000L, GLITCH_MAX * 1000L));
indiBrightCounter = indiMaxBright;
// скорость режима при запуске
flipTimer.setInterval(FLIP_SPEED[FLIP_EFFECT]);
//almTimer.stop();
}
void loop() {
if (dotTimer.isReady()) calculateTime();        // каждые 500 мс пересчёт и отправка времени
if (newTimeFlag && curMode == 0) flipTick();    // перелистывание цифр
dotBrightTick();                                // плавное мигание точки
backlBrightTick();                              // плавное мигание подсветки ламп
if (GLITCH_ALLOWED && mode == 0) glitchTick();  // глюки
buttonsTick();                                  // кнопки
settingsTick();                                 // настройки
}
void backlBrightTick() {
if (BACKL_MODE == 0 && backlBrightTimer.isReady()) {
if (backlMaxBright > 0) {
if (backlBrightDirection) {
if (!backlBrightFlag) {
backlBrightFlag = true;
backlBrightTimer.setInterval((float)BACKL_STEP / backlMaxBright / 2 * BACKL_TIME);
}
backlBrightCounter += BACKL_STEP;
if (backlBrightCounter >= backlMaxBright) {
backlBrightDirection = false;
backlBrightCounter = backlMaxBright;
}
} else {
backlBrightCounter -= BACKL_STEP;
if (backlBrightCounter <= BACKL_MIN_BRIGHT) {
backlBrightDirection = true;
backlBrightCounter = BACKL_MIN_BRIGHT;
backlBrightTimer.setInterval(BACKL_PAUSE);
backlBrightFlag = false;
}
}
setPWM(BACKL, getPWM_CRT(backlBrightCounter));
} else {
digitalWrite(BACKL, 0);
}
}
}
void dotBrightTick() {
if (dotBrightFlag && dotBrightTimer.isReady()) {
if (dotBrightDirection) {
dotBrightCounter += dotBrightStep;
if (dotBrightCounter >= dotMaxBright) {
dotBrightDirection = false;
dotBrightCounter = dotMaxBright;
}
} else {
dotBrightCounter -= dotBrightStep;
if (dotBrightCounter <= 0) {
dotBrightDirection = true;
dotBrightFlag = false;
dotBrightCounter = 0;
}
}
setPWM(DOT, getPWM_CRT(dotBrightCounter));
}
}
void changeBright() {
#if (NIGHT_LIGHT == 1)
// установка яркости всех светилок от времени суток
if ( (hrs >= NIGHT_START && hrs <= 23)
|| (hrs >= 0 && hrs < NIGHT_END) ) {
indiMaxBright = INDI_BRIGHT_N;
dotMaxBright = DOT_BRIGHT_N;
backlMaxBright = BACKL_BRIGHT_N;
} else {
indiMaxBright = INDI_BRIGHT;
dotMaxBright = DOT_BRIGHT;
backlMaxBright = BACKL_BRIGHT;
}
for (byte i = 0; i < 4; i++) {
indiDimm[i] = indiMaxBright;
}
dotBrightStep = ceil((float)dotMaxBright * 2 / DOT_TIME * DOT_TIMER);
if (dotBrightStep == 0) dotBrightStep = 1;

if (backlMaxBright > 0)
backlBrightTimer.setInterval((float)BACKL_STEP / backlMaxBright / 2 * BACKL_TIME);
indiBrightCounter = indiMaxBright;
  //change PWM to apply backlMaxBright in case of maximum bright mode
if (BACKL_MODE == 1) setPWM(BACKL, backlMaxBright);
#endif
}
void settingsTick() {
if (curMode == 1) {
if (blinkTimer.isReady()) {
sendTime(changeHrs, changeMins);
lampState = !lampState;
if (lampState) {
anodeStates[0] = 1;
anodeStates[1] = 1;
anodeStates[2] = 1;
anodeStates[3] = 1;
} else {
if (!currentDigit) {
anodeStates[0] = 0;
anodeStates[1] = 0;
} else {
anodeStates[2] = 0;
anodeStates[3] = 0;
}
}
}
}
}
void buttonsTick() {
btnSet.tick();
btnL.tick();
btnR.tick();
if (curMode == 1) {
if (btnR.isClick()) {
if (!currentDigit) {
changeHrs++;
if (changeHrs > 23) changeHrs = 0;
} else {
changeMins++;
if (changeMins > 59) {
changeMins = 0;
changeHrs++;
if (changeHrs > 23) changeHrs = 0;
}
}
sendTime(changeHrs, changeMins);
}
if (btnL.isClick()) {
if (!currentDigit) {
changeHrs--;
if (changeHrs < 0) changeHrs = 23;
} else {
changeMins--;
if (changeMins < 0) {
changeMins = 59;
changeHrs--;
if (changeHrs < 0) changeHrs = 23;
}
}
sendTime(changeHrs, changeMins);
}
} else if (curMode == 0) {
// переключение эффектов цифр
if (btnR.isClick()) {
if (++FLIP_EFFECT >= FLIP_EFFECT_NUM) FLIP_EFFECT = 0;
EEPROM.put(0, FLIP_EFFECT);
flipTimer.setInterval(FLIP_SPEED[FLIP_EFFECT]);
for (byte i = 0; i < 4; i++) {
indiDimm[i] = indiMaxBright;
anodeStates[i] = 1;
}
// показать эффект
newTimeFlag = true;
for (byte i = 0; i < 4; i++) indiDigits[i] = FLIP_EFFECT;
}
// переключение эффектов подсветки
if (btnL.isClick()) {
if (++BACKL_MODE >= 3) BACKL_MODE = 0;
EEPROM.put(1, BACKL_MODE);
if (BACKL_MODE == 1) {
setPWM(BACKL, backlMaxBright);
} else if (BACKL_MODE == 2) {
digitalWrite(BACKL, 0);
}
}
// переключение глюков
if (btnL.isHolded()) {
GLITCH_ALLOWED = !GLITCH_ALLOWED;
EEPROM.put(2, GLITCH_ALLOWED);
}
}
if (btnSet.isHolded()) {
anodeStates[0] = 1;
anodeStates[1] = 1;
anodeStates[2] = 1;
anodeStates[3] = 1;
currentDigit = false;
if (++curMode >= 2) curMode = 0;
switch (curMode) {
case 0:
hrs = changeHrs;
mins = changeMins;
secs = 0;
rtc.adjust(DateTime(2019, 12, 05, hrs, mins, 0));
changeBright();
break;
case 1:
changeHrs = hrs;
changeMins = mins;
break;
}
}
if (btnSet.isClick()) {
if (curMode == 1) currentDigit = !currentDigit; // настройка времени
}
}
void flipTick() {
if (FLIP_EFFECT == 0) {
sendTime(hrs, mins);
newTimeFlag = false;
}
else if (FLIP_EFFECT == 1) {
if (!flipInit) {
flipInit = true;
// запоминаем, какие цифры поменялись и будем менять их яркость
for (byte i = 0; i < 4; i++) {
if (indiDigits[i] != newTime[i]) flipIndics[i] = true;
else flipIndics[i] = false;
}
}
if (flipTimer.isReady()) {
if (!indiBrightDirection) {
indiBrightCounter--;            // уменьшаем яркость
if (indiBrightCounter <= 0) {   // если яроксть меньше нуля
indiBrightDirection = true;   // меняем направление изменения
indiBrightCounter = 0;        // обнуляем яркость
sendTime(hrs, mins);          // меняем цифры
}
} else {
indiBrightCounter++;                        // увеличиваем яркость
if (indiBrightCounter >= indiMaxBright) {   // достигли предела
indiBrightDirection = false;              // меняем направление
indiBrightCounter = indiMaxBright;        // устанавливаем максимум
// выходим из цикла изменения
flipInit = false;
newTimeFlag = false;
}
}
for (byte i = 0; i < 4; i++)
if (flipIndics[i]) indiDimm[i] = indiBrightCounter;   // применяем яркость
}
}
else if (FLIP_EFFECT == 2) {
if (!flipInit) {
flipInit = true;
// запоминаем, какие цифры поменялись и будем менять их
for (byte i = 0; i < 4; i++) {
if (indiDigits[i] != newTime[i]) flipIndics[i] = true;
else flipIndics[i] = false;
}
}

if (flipTimer.isReady()) {
byte flipCounter = 0;
for (byte i = 0; i < 4; i++) {
if (flipIndics[i]) {
indiDigits[i]--;
if (indiDigits[i] < 0) indiDigits[i] = 9;
if (indiDigits[i] == newTime[i]) flipIndics[i] = false;
} else {
flipCounter++;        // счётчик цифр, которые не надо менять
}
}
if (flipCounter == 4) {   // если ни одну из 4 цифр менять не нужно
// выходим из цикла изменения
flipInit = false;
newTimeFlag = false;
}
}
//byte cathodeMask[] = {1, 0, 2, 9, 3, 8, 4, 7, 5, 6};  // порядок катодов in14
}
else if (FLIP_EFFECT == 3) {
if (!flipInit) {
flipInit = true;
// запоминаем, какие цифры поменялись и будем менять их
for (byte i = 0; i < 4; i++) {
if (indiDigits[i] != newTime[i]) {
flipIndics[i] = true;
for (byte c = 0; c < 10; c++) {
if (cathodeMask[c] == indiDigits[i]) startCathode[i] = c;
if (cathodeMask[c] == newTime[i]) endCathode[i] = c;
}
}
else flipIndics[i] = false;
}
}
if (flipTimer.isReady()) {
byte flipCounter = 0;
for (byte i = 0; i < 4; i++) {
if (flipIndics[i]) {
if (startCathode[i] > endCathode[i]) {
startCathode[i]--;
indiDigits[i] = cathodeMask[startCathode[i]];
} else if (startCathode[i] < endCathode[i]) {
startCathode[i]++;
indiDigits[i] = cathodeMask[startCathode[i]];
} else {
flipIndics[i] = false;
}
} else {
flipCounter++;
}
}
if (flipCounter == 4) {   // если ни одну из 4 цифр менять не нужно
// выходим из цикла изменения
flipInit = false;
newTimeFlag = false;
}
}
}
// --- train --- //
else if (FLIP_EFFECT == 4) {
if (!flipInit) {
flipInit = true;
currentLamp = 0;
trainLeaving = true;
flipTimer.reset();
}
if (flipTimer.isReady()) {
if (trainLeaving) {
for (byte i = 3; i > currentLamp; i--) {
indiDigits[i] = indiDigits[i-1];
}
anodeStates[currentLamp] = 0;
currentLamp++;
if (currentLamp >= 4) {
trainLeaving = false; //coming
currentLamp = 0;
//sendTime(hrs, mins);
}
}
else { //trainLeaving == false
for (byte i = currentLamp; i > 0; i--) {
indiDigits[i] = indiDigits[i-1];
}
indiDigits[0] = newTime[3-currentLamp];
anodeStates[currentLamp] = 1;
currentLamp++;
if (currentLamp >= 4) {
flipInit = false;
newTimeFlag = false;
}
}
}
}
// --- elastic band --- //
else if (FLIP_EFFECT == 5) {
if (!flipInit) {
flipInit = true;
flipEffectStages = 0;
flipTimer.reset();
}
if (flipTimer.isReady()) {
switch (flipEffectStages++) {
case 1:
anodeStates[3] = 0; break;
case 2:
anodeStates[2] = 0;
indiDigits[3] = indiDigits[2];
anodeStates[3] = 1; break;
case 3:
anodeStates[3] = 0; break;
case 4:
anodeStates[1] = 0;
indiDigits[2] = indiDigits[1];
anodeStates[2] = 1; break;
case 5:
anodeStates[2] = 0;
indiDigits[3] = indiDigits[1];
anodeStates[3] = 1; break;
case 6:
anodeStates[3] = 0; break;
case 7:
anodeStates[0] = 0;
indiDigits[1] = indiDigits[0];
anodeStates[1] = 1; break;
case 8:
anodeStates[1] = 0;
indiDigits[2] = indiDigits[0];
anodeStates[2] = 1; break;
case 9:
anodeStates[2] = 0;
indiDigits[3] = indiDigits[0];
anodeStates[3] = 1; break;
case 10:
anodeStates[3] = 0;
//sendTime(hrs,mins);
break;
case 11:
indiDigits[0] = newTime[3];
anodeStates[0] = 1; break;
case 12:
anodeStates[0] = 0;
indiDigits[1] = newTime[3];
anodeStates[1] = 1; break;
case 13:
anodeStates[1] = 0;
indiDigits[2] = newTime[3];
anodeStates[2] = 1; break;
case 14:
anodeStates[2] = 0;
indiDigits[3] = newTime[3];
anodeStates[3] = 1; break;
case 15:
indiDigits[0] = newTime[2];
anodeStates[0] = 1; break;
case 16:
anodeStates[0] = 0;
indiDigits[1] = newTime[2];
anodeStates[1] = 1; break;
case 17:
anodeStates[1] = 0;
indiDigits[2] = newTime[2];
anodeStates[2] = 1; break;
case 18:
indiDigits[0] = newTime[1];
anodeStates[0] = 1; break;
case 19:
anodeStates[0] = 0;
indiDigits[1] = newTime[1];
anodeStates[1] = 1; break;
case 20:
indiDigits[0] = newTime[0];
anodeStates[0] = 1; break;
case 21:
flipInit = false;
newTimeFlag = false;
}
}
}
}
void burnIndicators() {
for (byte k = 0; k < BURN_LOOPS; k++) {
for (byte d = 0; d < 10; d++) {
for (byte i = 0; i < 4; i++) {
indiDigits[i]--;
if (indiDigits[i] < 0) indiDigits[i] = 9;
}
delay(BURN_TIME);
}
}
}
void glitchTick() {
if (!glitchFlag && secs > 7 && secs < 55) {
if (glitchTimer.isReady()) {
glitchFlag = true;
indiState = 0;
glitchCounter = 0;
glitchMax = random(2, 6);
glitchIndic = random(0, 4);
glitchTimer.setInterval(random(1, 6) * 20);
}
} else if (glitchFlag && glitchTimer.isReady()) {
indiDimm[glitchIndic] = indiState * indiMaxBright;
indiState = !indiState;
glitchTimer.setInterval(random(1, 6) * 20);
glitchCounter++;
if (glitchCounter > glitchMax) {
glitchTimer.setInterval(random(GLITCH_MIN * 1000L, GLITCH_MAX * 1000L));
glitchFlag = false;
indiDimm[glitchIndic] = indiMaxBright;
}
}
}
// динамическая индикация в прерывании таймера 2
ISR(TIMER2_COMPA_vect) {
indiCounter[curIndi]++;             // счётчик индикатора
if (indiCounter[curIndi] >= indiDimm[curIndi])  // если достигли порога диммирования
setPin(opts[curIndi], 0);         // выключить текущий индикатор

if (indiCounter[curIndi] > 25) {    // достигли порога в 25 единиц
indiCounter[curIndi] = 0;         // сброс счетчика лампы
if (++curIndi >= 4) curIndi = 0;  // смена лампы закольцованная

// отправить цифру из массива indiDigits согласно типу лампы
if (indiDimm[curIndi] > 0) {
byte thisDig = digitMask[indiDigits[curIndi]];
setPin(DECODER3, bitRead(thisDig, 0));
setPin(DECODER1, bitRead(thisDig, 1));
setPin(DECODER0, bitRead(thisDig, 2));
setPin(DECODER2, bitRead(thisDig, 3));
setPin(opts[curIndi], anodeStates[curIndi]);    // включить анод на текущую лампу
}
}
}
/*
Управление:
- Настройка времени:
- Левая кнопка - выбор, остальные "больше" и "меньше"
- Удержать "выбор" - настройка времени
- Клик по "выбору" - смена настройки часы/минуты
- Клик "больше" и "меньше" - изменение времени
- Удержать "выбор" - возврат к режиму часов

- Управление эффектами В РЕЖИМЕ ЧАСОВ:
- Удержание центральной кнопки включает и выключает "глюки"
- Клик по центральной кнопке переключает режимы подсветки ламп
- Дыхание
- Постоянное свечение
- Отключена
- Клик по правой кнопке переключает режимы перелистывания цифр
- Без эффекта
- Плавное угасание
- Перемотка по порядку числа
- Перемотка по катодам
- Поезд
- Резинка
*/
/*
//**************************НАСТРОЙКИ *************************
#define BOARD_TYPE 0
// тип платы часов:
// 0 - IN-12 turned (индикаторы стоят правильно)
#define DUTY 180        // скважность ШИМ. От скважности зависит напряжение! у меня 175 вольт при значении 180 и 145 вольт при 120
// ======================= ЭФФЕКТЫ =======================
// эффекты перелистывания часов
byte FLIP_EFFECT = 1;
// Выбранный активен при первом запуске и меняется кнопками. Запоминается в память
// 0 - нет эффекта
// 1 - плавное угасание и появление (рекомендуемая скорость: 100-150)
// 2 - перемотка по порядку числа (рекомендуемая скорость: 50-80)
// 3 - перемотка по порядку катодов в лампе (рекомендуемая скорость: 30-50)
// 4 - поезд (рекомендуемая скорость: 50-170)
// 5 - резинка (рекомендуемая скорость: 50-150)
// =======================  ЯРКОСТЬ =======================
#define NIGHT_LIGHT 1       // менять яркость от времени суток (1 вкл, 0 выкл)
#define NIGHT_START 23      // час перехода на ночную подсветку (BRIGHT_N)
#define NIGHT_END 7         // час перехода на дневную подсветку (BRIGHT)
#define INDI_BRIGHT 23      // яркость цифр дневная (1 - 24) !на 24 могут быть фантомные цифры!
#define INDI_BRIGHT_N 3     // яркость ночная (1 - 24)
#define DOT_BRIGHT 35       // яркость точки дневная (1 - 255)
#define DOT_BRIGHT_N 15     // яркость точки ночная (1 - 255)
#define BACKL_BRIGHT 250    // макс. яркость подсветки ламп дневная (0 - 255)
#define BACKL_BRIGHT_N 50   // макс. яркость подсветки ламп ночная (0 - 255, 0 - подсветка выключена)
#define BACKL_MIN_BRIGHT 20 // мин. яркость подсветки ламп в режиме дыхание (0 - 255)
#define BACKL_PAUSE 400     // пазуа "темноты" между вспышками подсветки ламп в режиме дыхание, мс
// =======================  ГЛЮКИ =======================
#define GLITCH_MIN 30       // минимальное время между глюками, с
#define GLITCH_MAX 120      // максимальное время между глюками, с
// ======================  МИГАНИЕ =======================
#define DOT_TIME 500        // время мигания точки, мс
#define DOT_TIMER 20        // шаг яркости точки, мс
#define BACKL_STEP 2        // шаг мигания подсветки
#define BACKL_TIME 5000     // период подсветки, мс
// ==================  АНТИОТРАВЛЕНИЕ ====================
#define BURN_TIME 10        // период обхода индикаторов в режиме очистки, мс
#define BURN_LOOPS 3        // количество циклов очистки за каждый период
#define BURN_PERIOD 15      // период антиотравления, минут
// *********************** ДЛЯ РЕДАКЦИИ ***********************
byte BACKL_MODE = 0; // Выбранный активен при запуске и меняется кнопками
byte FLIP_SPEED[] = {0, 130, 50, 40, 70, 70}; // скорость эффектов, мс (количество не меняй)
byte FLIP_EFFECT_NUM = sizeof(FLIP_SPEED); // количество эффектов
boolean GLITCH_ALLOWED = 1; // 1 - включить, 0 - выключить глюки. Управляется кнопкой
// --------- БУДИЛЬНИК ---------
#define ALM_TIMEOUT 30      // таймаут будильника
#define FREQ 900            // частота писка будильника
// пины
#define PIEZO 2   // пищалка
#define KEY0 3    // часы
#define KEY1 4    // часы 
#define KEY2 5    // минуты
#define KEY3 6    // минуты
#define BTN1 7    // кнопка 1
#define BTN2 8    // кнопка 2
#define GEN 9     // генератор
#define DOT 10    // точка
#define BACKL 11  // подсветка
#define BTN3 12   // кнопка 3
// дешифратор
#define DECODER0 A0
#define DECODER1 A1
#define DECODER2 A2
#define DECODER3 A3
// распиновка ламп
#if (BOARD_TYPE == 0)
const byte digitMask[] = {7, 3, 6, 4, 1, 9, 8, 0, 5, 2}; // маска дешифратора платы in12_turned (цифры нормальные)
const byte opts[] = {KEY0, KEY1, KEY2, KEY3}; // порядок индикаторов слева направо
const byte cathodeMask[] = {1, 6, 2, 7, 5, 0, 4, 9, 8, 3}; // порядок катодов in12
#elif (BOARD_TYPE == 1)
const byte digitMask[] = {2, 8, 1, 9, 6, 4, 3, 5, 0, 7}; // маска дешифратора платы in12 (цифры вверх ногами)
const byte opts[] = {KEY3, KEY2, KEY1, KEY0}; // порядок индикаторов справа налево (для IN-12 turned) и ин-14
const byte cathodeMask[] = {1, 6, 2, 7, 5, 0, 4, 9, 8, 3}; // порядок катодов in12
#elif (BOARD_TYPE == 2)
const byte digitMask[] = {9, 8, 0, 5, 4, 7, 3, 6, 2, 1}; // маска дешифратора платы in14
const byte opts[] = {KEY3, KEY2, KEY1, KEY0};// порядок индикаторов справа налево (для IN-12 turned) и ин-14
const byte cathodeMask[] = {1, 0, 2, 9, 3, 8, 4, 7, 5, 6}; // порядок катодов in14
#elif (BOARD_TYPE == 3)
const byte digitMask[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}; / тут вводим свой порядок пинов
const byte opts[] = {KEY0, KEY1, KEY2, KEY3};// свой порядок индикаторов
const byte cathodeMask[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}; // и свой порядок катодов
#endif
/*
ард ног ном
А0  7   4
А1  6   2
А2  4   8
А3  3   1
*/
// отправить на индикаторы
void sendTime(byte hours, byte minutes) {
indiDigits[0] = (byte)hours / 10;
indiDigits[1] = (byte)hours % 10;
indiDigits[2] = (byte)minutes / 10;
indiDigits[3] = (byte)minutes % 10;
}
// для эффектов
void setNewTime() {
newTime[0] = (byte)hrs / 10;
newTime[1] = (byte)hrs % 10;
newTime[2] = (byte)mins / 10;
newTime[3] = (byte)mins % 10;
}
byte minsCount = 0;
void calculateTime() {
dotFlag = !dotFlag;
if (dotFlag) {
dotBrightFlag = true;
dotBrightDirection = true;
dotBrightCounter = 0;
secs++;
if (secs > 59) {
newTimeFlag = true;// флаг что нужно поменять время
secs = 0;
mins++;
minsCount++;
if (minsCount >= 15) {// каждые 15 мин
minsCount = 0;
DateTime now = rtc.now();// синхронизация с RTC
secs = now.second();
mins = now.minute();
hrs = now.hour();
}

if (mins % BURN_PERIOD == 0) burnIndicators();     // чистим чистим!

/*if (!alm_flag && alm_mins == mins && alm_hrs == hrs && true) {
mode = 0;
alm_flag = true;
almTimer.start();
almTimer.reset();
}*/
}
if (mins > 59) {
mins = 0;
hrs++;
if (hrs > 23) hrs = 0;
changeBright();
}
if (newTimeFlag) setNewTime();// обновляем массив времени
/*
if (mode == 0) sendTime(hrs, mins);
if (alm_flag) {
if (almTimer.isReady() || true ) {
alm_flag = false;
almTimer.stop();
mode = 0;
noTone(PIEZO);
}
}
*/
}
/*
// мигать на будильнике
if (alm_flag) {
if (!dotFlag) {
noTone(PIEZO);
for (byte i = 1; i < 7; i++) digitsDraw[i] = 10;
} else {
tone(PIEZO, FREQ);
sendTime(hrs, mins);
}
}
*/
}
//мини-класс таймера, версия 2.0
//использован улучшенный алгоритм таймера на millis
//алгоритм чуть медленнее, но обеспечивает кратные интервалы и защиту от пропусков и переполнений
class timerMinim
{
public:
timerMinim(uint32_t interval);	// объявление таймера с указанием интервала
void setInterval(uint32_t interval);	// установка интервала работы таймера
boolean isReady();	// возвращает true, когда пришло время. Сбрасывается в false сам (AUTO) или вручную (MANUAL)
void reset();	// ручной сброс таймера на установленный интервал
private:
uint32_t _timer = 0;
uint32_t _interval = 0;
};
timerMinim::timerMinim(uint32_t interval) {
_interval = (interval != 0) ? interval : 5;
_timer = millis();
}
void timerMinim::setInterval(uint32_t interval) {
_interval = (interval != 0) ? interval : 5;
_interval = interval;
}
boolean timerMinim::isReady() {
uint32_t thisMls = millis();
if (thisMls - _timer >= _interval) {
do {
_timer += _interval;
if (_timer < _interval) break;          // переполнение uint32_t
} while (_timer < thisMls - _interval);  // защита от пропуска шага
return true;
} else {
return false;
}
}
void timerMinim::reset() {
_timer = millis();
}