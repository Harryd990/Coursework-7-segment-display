#include "mbed.h"
#include <unordered_map>
#include <list>

/*
what to talk about in write up:
indexing issues 
why i chose list 
hash table 
need to clear leds after each one is diplayed 
why chose binary store
button 4 issues (has to be pressed at exaclt correct time)
getting the morse code reader to stop reading when less then 5 
what to do if the morse code wasnt a possible option 
*/

/*
add basic code to header file 
add interupt so if other buttom is pressed it starts displaying that instead
change the lists to arrays (prolly) // vectors 
*/


/*
hash table to link Characters to their LEDs
eg A = 35
LED combination stored as 8 bit integer
A = 1, B = 2, C = 4, D = 8, E = 16, F = 32, G = 64, DP = 128
so this shows that to show the character A on the display you need lights F B A to be turned on 
*/
DigitalOut A(D0);
DigitalOut B(D1);
DigitalOut C(D2);
DigitalOut D(D3);
DigitalOut E(D4);
DigitalOut F(D5);
DigitalOut G(D6);
DigitalOut DP(D7);
DigitalIn button1(D8, PullUp);
DigitalIn button2(D9, PullUp);
DigitalIn button3UP(D10, PullUp);
DigitalIn button4UP(D11, PullUp);
Timer buttontimer;



// array of lights so i can reference just the number (7) and it will turn on d7
DigitalOut leds[8] = {
    DigitalOut(D0), DigitalOut(D1), DigitalOut(D2), DigitalOut(D3),
    DigitalOut(D4), DigitalOut(D5), DigitalOut(D6), DigitalOut(D7)
};

/*
dot = 0
dash = 1
look up table for give in binary int ( morse code )
and get out a character 
start bit(s) as the actual morse code is 5 bits max 
so before each morse code message 101 is added
as for some ones its 000 and others 0000 which is the same integer so start bit is added
leading 0s are added to fill it up to 8 bits (kinda unessery)
*/
unordered_map<uint8_t, char> morse
{
    {0b00010101, 'A'},
    {0b01011000, 'B'},
    {0b01011010, 'C'},
    {0b00101100, 'D'},
    {0b00001010, 'E'},
    {0b01010010, 'F'},
    {0b00101110, 'G'},
    {0b01010000, 'H'},
    {0b00010100, 'I'},
    {0b01010111, 'J'},
    {0b00101101, 'K'},
    {0b01010100, 'L'},
    {0b00010111, 'M'},
    {0b00010110, 'N'},
    {0b00101111, 'O'},
    {0b01010110, 'P'},
    {0b01011101, 'Q'},
    {0b00101010, 'R'},
    {0b00101000, 'S'},
    {0b00001011, 'T'},
    {0b00101001, 'U'},
    {0b01010001, 'V'},
    {0b00101011, 'W'},
    {0b01011001, 'X'},
    {0b01011011, 'Y'},
    {0b01011100, 'Z'},
    {0b10111111, '0'},
    {0b10101111, '1'},
    {0b10100111, '2'},
    {0b10100011, '3'},
    {0b10100001, '4'},
    {0b10100000, '5'},
    {0b10110000, '6'},
    {0b10111000, '7'},
    {0b10111100, '8'},
    {0b10111110, '9'}
};

unordered_map<char, uint8_t> segments = 
{
    {'A', 0b00100011}, // a,b,f
    {'B', 0b01101100}, // c,d,f,g
    {'C', 0b01100001}, // a,f,g
    {'D', 0b01011010}, // b,d,e,g
    {'E', 0b01001001}, // a,d,g
    {'F', 0b01010001}, // a,e,g
    {'G', 0b11001100}, // c,d,g,dp
    {'H', 0b01110100}, // c,e,f,g
    {'I', 0b10010000}, // e,dp
    {'J', 0b10001100}, // c,d,dp
    {'K', 0b11110000}, // e,f,g,dp
    {'L', 0b00011000}, // d,e
    {'M', 0b00010101}, // a,c,e
    {'N', 0b01000100}, // c,g
    {'O', 0b01100011}, // a,b,f,g
    {'P', 0b01010011}, // a,b,e,g
    {'Q', 0b01100101}, // a,c,f,g
    {'R', 0b01010000}, // e,g
    {'S', 0b01001101}, // a,c,d,g
    {'T', 0b00110001}, // a,e,f
    {'U', 0b00011100}, // c,d,e
    {'V', 0b10011100}, // c,d,e,dp
    {'W', 0b11100010}, // b,f,g,dp
    {'X', 0b00110110}, // b,c,e,f
    {'Y', 0b11100100}, // c,f,g,dp
    {'Z', 0b10001111}, // a,b,c,d,dp
    {'0', 0b00111111}, // a,b,c,d,e,f
    {'1', 0b00000110}, // b,c
    {'2', 0b01011011}, // a,b,d,e,g
    {'3', 0b01001111}, // a,b,c,d,g
    {'4', 0b01100110}, // b,c,f,g
    {'5', 0b01101101}, // a,c,d,f,g
    {'6', 0b01111101}, // a,c,d,e,f,g
    {'7', 0b00000111}, // a,b,c
    {'8', 0b01111111}, // a,b,c,d,e,f,g
    {'9', 0b01101111}, // a,b,c,d,f,g
    {' ', 0b00000000}  // blank
};




/*
takes input character that we want to display 
outputs a list of true/false coresponding to if the dp light should be on
... all the way to light A
*/
list<bool> parser(char input)
{
  // this part converts our string into each individual character of the string



    list<bool> result;
    uint8_t binval = segments.at(input); // look up in table what the binary value linked to letter is 
    int counter = 7; //counter is 7 cos 8 bits with 0 indexing 
    while (counter >= 0)
    {
      if(binval & (1 << counter)) //checks if the bit in slot x is 1 or 0 
      {
        result.push_back(true); //if 1 add true to list 

      }
      else
      {
        result.push_back(false); // if bit is 0 (else) then add false to list 
      }
      counter--;
      
    }
    
    return result;
}

/*
should take the list outputted by parser and turn on the lights from t/f values 
starts from dp (if index 0 is true)
goes whole way till index 7 (if a is true)
then should turn on chorisponding light 
*/
void lightdisplay(list<bool> values)
{
  int counter = 0;
  while (counter < 8)
  {
    if(*next(values.begin(), counter)) // check t/f at counters index
    {
      int lightnumb = (7-counter); // flip the counter value (as the decimal point is first item in list but is the last D (d7)
      leds[lightnumb] = 1; //turn on the light at that index

    }
    counter++;
    
  }


}

// goes through and clears all the lights
void lightClear()
{
  int i = 0;
  while (i < 8)
  {
    leds[i] = 0; 
    i++;

  }
  
}
void combination(string input)
{
  int stringLen = input.size();
    int counter = 0;
  while (counter < stringLen)
  {
    
    char currentChr = toupper(input[counter]); // sets the character in the string at counter (this is the one we work on) and capitalises it


    lightdisplay(parser(currentChr));// call all the funcs on eachother 
    thread_sleep_for(1000);// wait a sec so light can be seen
    lightClear(); // resert all leds to 0 (off) so the next letter can be displaed
    counter++;
    
  }


  

}



/*
will be called when button 3 is pressed calling the morse coder function 

records how long button was held for 
if button is held for 0 -> 0.2 secconds = dot
if button helf for 0.2 -> 1 secconds = dash 
if no button was pressed for 1 seccond calculate what character was inputted 

returns a string 
after button is pressed 
new list of bools is made (dot = false dash = true)
record inputs for that character 
gap happens 
character is displayed on the display 
character is added to a string 

repetes untill button is held for 2+ secconds to show that all the characters is enetered 
after all characters are entered word is displayed 


2 halfs 
input 
= timer after x secconds dot after y its a dash + extras 

comuter
store dots and dashes as binary number using bitshifts / binary multiplication 
then lookup table for binary to characters 
returns string 
*/
int MorseReadin()
{
  float time1 = 0;
  bool timerRunning = false;
  
  
  
  
while(true)
{

  if(button4UP == 0)
    {
      return -1;
    }
  //should be up
    if(button3UP == 0 ) // if button is pressed this will be true 
    {
      
      buttontimer.start();
      timerRunning = true;
      
    }
    // should happen when button 3 has just stopped rtunning so when its 1 and the timer is still going 
    if(button3UP == 1 && timerRunning )
    {
      lightClear();
      time1 = buttontimer.elapsed_time().count() / 1000000.0f; // convert into secconds
      buttontimer.stop();
      printf("time1: %.3f seconds\r\n", time1);
      buttontimer.reset();
      timerRunning = false;
      
    }


    if(time1 >=0.40f)
      {
        printf("returned a 1");
        return 1;
        

        
      }
    if(time1 >= 0.05f && time1 <= 0.40f)
      {
        printf("returned a 0");
        return 0;
      }
     

}
printf("morseread in is broken");
return 0;
}
    
    
    
    

  
      
    


  


char MorseCharGet()
{
  uint8_t currentCharbits = 0b101; // adds the start bits to the front 
  int currentCharLength = 3;

  while (currentCharLength < 8) // checks if buttom 4 is pressed (thats the character recorded (then front load 0s if necesary))
  {
    int bit = MorseReadin();
    if(bit == -1) // if a 1 was returned (buton 4 was pressed within the morse read then stop and then perform the bin-> char convert on whats currently there)
    {
      
      break;
    }
    printf("gothere");
    currentCharbits = (currentCharbits << 1) | bit; // reads 1 or 0 and adds it to our current bits 
    currentCharLength++; 
    
  
  }
  // leading 0s area already techniquly added 
  char output = morse.at(currentCharbits);
  lightdisplay(parser(output));
  thread_sleep_for(500);
  lightClear();
  return(output);

  
  

}



string MorseCoder()
{
  string output = ""; // output = nothing at start

  while (true)
  {
    while (button3UP == 1 && button4UP == 1) // if nether button is pressed just chil
    {
      thread_sleep_for(10);
    }

    if (button4UP == 0) // if button 4 is pressed then end and return out string 
    {
      while (button4UP == 0) // adds a chill step for if we ae hilding and then returns out out
      {
        thread_sleep_for(10);
      }
      return output;
    }
    // gets a char and then adds it to out string (output)

    char currentChar = MorseCharGet();
    output += currentChar;

    while (button4UP == 0)
    {
      thread_sleep_for(10);
    }
  }
}




int main()
{
  
  string word1 = "harry";
  string word2 = "duff5";

  /*
  combination(word1);
  combination(word2);
  */
  

  

 while (true)
 {
  
 /*
 if(button4UP == 0)
  {
    MorseCoder();

  }
 */
  
  
    combination(MorseCoder());
  
  
  
  
  
  /*
  if (button3UP == 0)
  {
   lightdisplay(parser('0'));
   thread_sleep_for(100);
   lightClear();
  }
  if(Button3Down == 0)
  {
    lightdisplay(parser('3'));
    thread_sleep_for(100);
    lightClear();
  }
  */
  
 

  if (button1 == 0)
  {
    combination(word1);
  }
  else if (button2 == 0)
  {
    combination(word2);
  }
  
 }  
}