
#include <Arduino.h>   // Schnittstelle zwischen dem Standard-C++-Code und Arduino


void setup() {
// Einmalige Ausführung:
  Serial.begin(9600); // Baudrate für serielle Kommunikation
}

void loop() {
// Zyklische Ausführung
  
 // Empfangen
  if (Serial.available() > 0) {                       // Warten und Empfangen auf Antwort
   String input = Serial.readStringUntil('\n');       // Bis "Enter" auslesen und in "input" abspeichern
   input.trim();                                      // Entfernung von überflüssigen Leerzeichen

 // Parsing - Operatoren
 int opPos[5]= {-1,-1,-1,-1,-1};      // Operator-Position aus Input-String (max. 5)
 char opType[5];                                     // Operator-Typ: '+', '-', '*', '/'
 int opCount = 0;                                     // Operator-Anzahl 

for (int i = 0; i < input.length(); i++) {            // Wiederholen = Gesamtanzahl der Zeichen in String "input"
    char c = input.charAt(i);                         // c = Aktuelles Zeichen an Stelle i
    
    if (c == '+' || c == '-' || c == '*' || c == '/') {   // c = Aktuelles Zeichen an Stelle i
        if (opCount < 5) {                               // Sicherstellen, dass max. 5 Operatoren erfasst werden
            opPos[opCount] = i;                           
            opType[opCount] = c;   
            opCount++;          
        } else { 
          Serial.println("Error: Operatorenanzahl > 5, es konnte nicht die gesamte Rechung erfasst werden.");
        }  
  
    }
}

 // Parsing - Ziffern
    float values[6]= {0,0,0,0,0,0};        // Ziffern als Fliesskommazahl aus Input-String 
    int valCount = 0;                                 // Ziffernanzahl

    // Erste Ziffer
    values[0] = input.substring(0, opPos[0]).toFloat();     // Erste Ziffer wird in ersten Index [0] gespeichert
    valCount = 1;                                           

    // Alle weiteren Ziffern
    for (int i = 0; i < opCount; i++) {                           // Wiederholung = Anzahl gefundener Operatoren
      if (i < opCount - 1) {                                      // Nur Ausführen, wenn mind. 2 Werte noch nicht gespeichert wurden.
        values[i + 1] = input.substring(opPos[i] + 1, opPos[i + 1]).toFloat(); // Ausschneiden der Ziffern anhand der Operator-Positionen
      } else {                                                    
        values[i + 1] = input.substring(opPos[i] + 1).toFloat();  // Speichern des letzten Werts
      }
      valCount++;                                                 // Hochzählen der Ziffernanzahl
    }

    // Berechnung
    if (opPos[0]  != -1 ) {   // Ausführen wenn mindestes ein Operator enthalten ist
                              // Beipielrechung: 10 + 5 * 2 - 2

      float product;      // Zwischenergebnis bei Multiplikation
      float quotient;     // Zwischenergebnis bei Division
      float result;       // Endergebnis

     for (int k = 0; k < opCount; k++) {  // Wiederholen = Anzahl Operatoren

        if (opPos[k] != -1 && opType[k] == '-') {   // Wenn Operator "-" in Position "k" enthalten ist
          values[k + 1] = -values[k + 1];           // negative Zahl          | (values[3]) = -2
          opType[k] = '+';                          // "-" Operator in "+"    | 10 + 5 * 2 + -2
        }                                         

      }

      for (int i = 0; i < opCount; i++) {       // Wiederholen = Anzahl Operatoren

        if (opPos[i] != -1 && opType[i] == '*') {  // Wenn Operator "*" in Position "i" enthalten ist

          product = values[i] * values[i + 1]; // Multiplikation                                        | (values[1]) 5 * (values[2]) 2 = 10
          values[i] = 0;                       // Eleminierung von Factor 1                             | values[1] = 0
          values[i+1] = product;               // Eleminierung von Factor 2 und Ersetzen durch Produkt  | values[2] = 10
          opType[i] = '+';                     // Eleminierung der Multiplikation                       | opType[1] = "+"              
                                               //                                                       | 10 + 0 + 10 + -2
         }

        if (opPos[i] != -1 && opType[i] == '/') { // Wenn Operator "/" in Position "i" enthalten ist

          if (values[i + 1] != 0) { // Division druch "0" nicht möglich 
            quotient = values[i] / values[i + 1]; // Division
            values[i] = 0;                        // Eleminierung von Dividend    
            values[i+1] = quotient;               // Eleminierung von Divisor und Ersetzen durch Quotient    
            opType[i] = '+';                      // Eleminierung der Division
          } else {
            Serial.println("Error: Teilen durch 0 nicht moeglich");
          }                   

         }

      }

    result = values[0];     // Ergebnis enthält Basiswert

     for (int j = 0; j < opCount; j++) {  // Wiederholen = Anzahl Operatoren
                                          // Beipielrechung: 10 + 0 + 10 + - 2

        if (opPos[j] != -1 && opType[j] == '+') {   // Wenn Operator "+" enthalten an Position "j" enthalten ist

        result = result + values[j+1];    // Addition | (result) 10 + (values[1]) 0 = 10
                                          // Addition | (result) 10 + (values[2]) 10 = 20
         }                                // Addition | (result) 20 + (values[3]) -2 = 18

      }

    // Senden
    Serial.println(result);  // Endergebnis | 18.00 

    } else { // Ende von if (opPos[0] != -1)
      Serial.println("Error: Kein gueltiger Operator");
     }
 } // Ende von if (Serial.available() > 0)
} // Ende von void loop()