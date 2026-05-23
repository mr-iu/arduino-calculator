#include <iostream>     // Die Standard-Bilibiotech für Ein- und Ausgabe
#include <string>       // Optimierte Textbearbiertung
#include <limits>       // Datenpuffeverwaltung / "Ignorieren" von Resten im Puffer
#include <windows.h>    // Windows-Hardware-Befehle
#include <fstream>      // Arbeiten mit Dateien (Logging)


// Funktion (HANDLE) für VERBINDUNGSAUFBAU
HANDLE openSerialPort(const std::string& portName) {

   HANDLE hSerial = CreateFileA(       //CreateFileA = Windows-Befehl zum Oeffnen des seriellen Hardware-Ports
      portName.c_str(),                // Name des Ports
      GENERIC_READ | GENERIC_WRITE,    // Lesen und Schreiben
      0,                               // Exklusive Port-Nutzung
      NULL,                            // Sicherheits-Einstellung (Standard)
      OPEN_EXISTING,                   // Nur oeffnen bei Hardware-Anschluss
      FILE_ATTRIBUTE_NORMAL,           // Standard-Datei-Einstellungen
      NULL                             // Keine Vorlagen Datei
   );

   // Pruefung auf erflogreichen Verbindungsaufbau
   if (hSerial == INVALID_HANDLE_VALUE) {    // Verbindungsaufbau nicht efolgreich, INVALID_HANDLE_VALUE = Spezifischen Fehlerwert ausWindows-API
      std::cerr << "Error: Der Port " << portName << " konnte nicht geoeffnet werden." << std::endl;    // Fehlerbenachrichtung an Nutzer
      return INVALID_HANDLE_VALUE;
   }

   // "Formular" (DCB) fuer die UART-Parameter vorbereiten
   DCB dcbSerialParams = { 0 };                             // Leere DCB Struktur (alle Werte auf 0)
   // UART-Konfiguration
   dcbSerialParams.DCBlength = sizeof(dcbSerialParams);     // Groesse des Struktur-Datenpakets (in Byte)
   dcbSerialParams.BaudRate = CBR_9600;                     // Baudrate = 9600 Bits pro Sekunde (Standard fuer Arduino)
   dcbSerialParams.ByteSize = 8;                            // Ein Paket besteht aus 8 Bits (1 Byte)
   dcbSerialParams.StopBits = ONESTOPBIT;                   // Markiert das Ende des Zeichens
   dcbSerialParams.Parity = NOPARITY;                       // Keine Fehlerpruefungs-Bits (einfachste Form)
   dcbSerialParams.fDtrControl = DTR_CONTROL_ENABLE;        // Data Terminal Ready => Arduino-Reset für Synschronisation
   dcbSerialParams.fRtsControl = RTS_CONTROL_ENABLE;        // Sendefreigbae an Arduindo erteilen

   //Setzen der Parameter
   BOOL commState = SetCommState(hSerial, &dcbSerialParams); //Konfigurierten Werte (aus dem DCB) an das Windows-Betriebssystem übertragen (commState als Erfolgrpruefung)

   if (commState == FALSE) {                                                              // DCB Konfiguration nicht erfolgreich
      std::cerr << "Error: Port-Einstellung konnte nicht gesetzt werden" << std::endl;    // Fehlerbenachrichtung an Nutzer
      CloseHandle(hSerial);                                                               //Beenden der HANDLE-FUnktion
      return INVALID_HANDLE_VALUE;
   }

   return hSerial;                                         // Handle => Eindeutige Windows-Kennung für Port (aktiver Zugangsschlüssel zur Hardware)
}

// Funktion für SENDEN
bool sendCalc (HANDLE hSerial, std::string calc) {         // Zugangsschlüssel für Komm. (HANLDE) und Rechnung (Sting)

   calc +=  "\n";               // Abschlusskennung via "\n"
   DWORD bytesWritten;          // Anzahl versendeter Bytes

   // WriteFile als Windows-Funktion, für Sendung ueber Kabel
   BOOL success = WriteFile(
      hSerial,               // Zugangsschlüssel
      calc.c_str(),          // Rechung als String
      (DWORD)calc.length(),  // Laenge der Nachricht in Byte
      &bytesWritten,         // Adresse fuer Erfolgsbestätigung
      NULL                   // Standard-Modus
   );

    return (success && bytesWritten > 0);    // Erfolgsnachweis
}

// Funktion für EMPFANGEN
std::string receiveResult(HANDLE hSerial) {

    char buffer[256];            // Temporäres Lager, für eingehenden String
    DWORD bytesRead = 0;         // Anzahl der gelesenen Zeichen
    std::string result = "";     // Ergebnis-String als Rückgabe-Wert
    COMSTAT comStat;             // Windows-API Struktur, enthält Infos über Port-Zustand
    DWORD errors;                // Postive Ganzzahl als Fehlercode

    ClearCommError(hSerial, &errors, &comStat);   // Abfrage ob Daten in Buffer enthalten und gg. Löschen des Fehlerspeichers

    if (comStat.cbInQue > 0) {   // Wenn > 0 Byte in Warteschlange (Nur Auslesen, wenn Daten in Windows-System-Buffer)

      DWORD bytesToRead = comStat.cbInQue; // Anzahl der zu lesenden Zeichen
        
      // ReadFile als Windows-Funktion, für Auslesen des Windows-System-Buffers
      ReadFile(hSerial, buffer, bytesToRead, &bytesRead, NULL);    
      buffer[bytesRead] = '\0';  // Markiert das Ende der empfangenen Daten direkt nach dem letzten Zeichen
      result = buffer;           // Empfangenes Ergebnis (String)

    } else { 
      std::cerr << "Error: Keine Daten empfangen." << std::endl;    // Fehlerbenachrichtung an Nutzer
    } 

    return result;               // Ergebnis-String als Rückgabe-Wert
}

int main() {


   // --- VERBINDUNGSAUFBAU ---

   std::string portNumber;       // COM-Port-Nummer für PC-Arduino Kommunikation
   bool foundPort = false;       // Status-Variable für erflgreichen Verbindungsaufbau
   std::string ARDUINO_PORT;     // Windows-Pfad für COM-Port
   HANDLE hSerial;               // Zugangsschlüssel für PC-Arduino Kommunikation

   do { // COM-Port Eingabe
      std::cout << "Bitte Port-Nummer eingeben (nur die Zahl, z.B. 3): ";
      std::cin >> portNumber;                                                    // Nutzereingabe der COM-Port-Nummer + "Enter"

      std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');        // Den Puffer leeren, damit das 'Enter' von der Port-Eingabe, nicht die erste Rechnung (getline) stoert.

      ARDUINO_PORT = "\\\\.\\COM" + portNumber;                                  // Namespace-Pfad für serielle Schnittstelle

      hSerial = openSerialPort(ARDUINO_PORT);                                    // Erstellung des Zugangsschlüssel des COM-Ports

      // Pruefung auf erfolgreichen Verbindungsaufbau
      if (hSerial == INVALID_HANDLE_VALUE) {
         // Fehler gefunden, do-Schleife wird wiederholt
         std::cerr << "Error: Verbindungsaufbau zu Arduino nicht erfolgreich." << std::endl;          // Fehlerbenachrichtung an Nutzer
      } else {
         foundPort = true;
         Sleep(2000);                                                            // Arduino Zeit zum Booten geben
         PurgeComm(hSerial, PURGE_RXCLEAR | PURGE_TXCLEAR | PURGE_RXABORT | PURGE_TXABORT);           // Sende- und Empfangspuffer bereinigen                                                           // Arduino Zeit zum Booten geben
      }

   } while (foundPort == false);                                                 // Wiederholung bis Verbidnungsaufbau erfolgreich

   std::cout << "Die Verbindung zu " << ARDUINO_PORT << " wurde erfolgreich aufgebaut" << std::endl; // Erfolgsbenachrichtigung für Nutzer
   std::cout << " "<< std::endl;


   // --- NUZUTEREiNFUEHRUNG ---

    std::cout << "--- Willkommen zum Arduino-Taschenrechner! ---"<< std::endl;
    std::cout << "Verwendbare Operatoren: +, -, *, /"<< std::endl;
    std::cout << "(Bis zu 5 Operationen in Reihe moeglich.)"<< std::endl;
    std::cout << "Beenden des Programms erfolgt ueber die Eingabe 'e'"<< std::endl;
    std::cout << " "<< std::endl;


    // --- SENDEN ---

    std::string userInput;          // Nutzereingabe Rechnung
    std::string cleanInput = "";    // Bereinigte Nutzereingabe
    bool inputError = false;        // Status-Variable für nicht korrekte Nutzereingabe
    bool closeProgramm = false;     // Status-Variable => Nutzerafforderung das Programm zu beenden

    // LOGGING: Erstellung der Logging-Datei
    std::ofstream logFile;
    logFile.open("arduino_rechner_nachrichtenaustausch.txt", std::ios::app);

    if (logFile.is_open() == false) {
    std::cerr << "Error: Datei konnte nicht zum Speichern geoeffnet werden." << std::endl;
    }

   do {  // Wiederholbare Rechnungsaufforderung

         // Eingabe Überprüfung
      do {  // Wiederholung bis korrekte Nutzereingabe
      inputError = false;
      cleanInput = "";
    
      std::cout << "Bitte Rechnung eingeben: ";    // Eingabeaufforderung für den Nutzer
      std::getline(std::cin, userInput);           // Bestaetigung der Eingabe durch Enter

         for (char c : userInput) {                   // Zeichen der Eingabe squenziell geprüft
            if (c == ' ') {                                                                    // Leerzeichen werden ignoriert
               // Ignorieren
            } 
            else if (isdigit(c) || c == '+' || c == '-' || c == '*' || c == '/' || c == '.') { // Nur Ziffern (isdigit) und die Operatoren sind freigegeben
               cleanInput += c;                        // Zugelassene Zeichen in bereinigte Nutzereingabe aufnehmen
            } 

            else if (c == 'e') {                                                                // "e" als Befehl für Programm-Exit
               closeProgramm = true;
            } 

            else {
               std::cout << "Error: '" << c << "' ist nicht erlaubt." << std::endl;   // Fehlerbenachrichtung an Nutzer          
               inputError = true;                                                
            }
         }

      } while (inputError == true); // Wiederholung bis korrekte Nutzereingabe

      if (closeProgramm != true) {  // Senden der Rechung efolgt, wenn Prgramm nicht geschlossen werden soll

         std::string calc = cleanInput;

         if (sendCalc(hSerial, calc)) {                                             // Senden der Rechnung (Nutzereingabe) an Arduino 
            std::cout << "... Rechnung an Arduino gesendet ..." << std::endl;       // Sendebestätigung an Nutzer

            // LOGGING: Schreiben der versendeten Rechung in Datei
            logFile << "PC: " << calc << std::endl;

            Sleep(100);            // Abwarten der Berechung


            // --- EMPFANGEN ---
         
            std::string result = receiveResult(hSerial);                           // Empfangen des Arduino-Rechnergebnisses 

            // Fehlerpruefung auf leere Antwort
            if (result.empty() == false) { 
               std::cout << "= " << result << std::endl;

               // LOGGING: Schreiben des empfangenen Ergebnisses in Datei
               logFile << "uC: " << result << std::endl;
               logFile << "-------------------" << std::endl;  // Trennlinie für die Übersicht

            } else {
               std::cerr << "Error: Es wurde kein Ergbnis empfangen." << std::endl;             // Fehlerbenachrichtung an Nutzer
            }

         } else { // (sendCalc(hSerial, calc)
            std::cerr << "Error: Nachricht konnte nicht gesendet werden." << std::endl;         // Fehlerbenachrichtung an Nutzer
         }

      } else { // (closeProgramm != true)
      std::cout << "Bestaetige das Beenden des Programms mit Enter." << std::endl;              // Benachrichtung des Nutzers über Beendung des Programms
      }

   } while (closeProgramm == false);                                        // Wiederholung bis Beenden des Programms


   // BEENDEN

    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');     // Eingabepuffer bereinigen, Warten auf "Enter"

    // LOGGING: Schliessen der Datei
    logFile.close();

    return 0;  // Erfolgsbenachrichtung an Windows
}