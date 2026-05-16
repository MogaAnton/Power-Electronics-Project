#include "codeWrapper.h"

class VirtualCode:public CodeWrapper
{
public:    
    VirtualCode();
    void stepProcess();

    void decodeInports(sInports*, sOutports*);
    void encodeOutports(sOutports*);
private:
    
    //encodeOutports
    void outNormalPortOperation(sOutports*);
    void ocTimer(sOutports*);
    void stepTimer(sOutports*);

    //Init
    void initRegisters();

    //stepProcess

    void triggerInterrupts();
    void stepADC();


    uint8_t num;
	uint16_t adcResult[2];
	float filteringFactor;
	float voltageDivider;
	
	
	void readADC_it(uint8_t ch){
	    ADMUX &= 0b11100000; //Resetează canalul de conversie
	    ADMUX |= ch; //Setează canalul conversiei
	    ADCSRA |= (1<<6); //Începe conversia
	}
	
	ISR(ADC_vect)
	{
	    uint8_t adc_l = ADCL;
	    uint8_t adc_h = ADCH;
	    if((ADMUX & 7) == 0) //if current conversion is for ch0, retrigger for ch1
	    {
	        //
	        adcResult[0] = adcResult[0]*filteringFactor +  ((adc_h << 8) | adc_l)*(1-filteringFactor);
	        readADC_it(1);
	    }
	    else
	    {
	        adcResult[1] = adcResult[1]*filteringFactor +  ((adc_h << 8) | adc_l)*(1-filteringFactor);
	        readADC_it(0);
	    }
	}
	
	ISR(TIMER0_OVF_vect)
	{
	    uint16_t valueADCUout = adcResult[0]; //ch0 contains feedback voltage
	    uint16_t valueADCUsp = adcResult[1]; //ch1 contains setpoint voltage
	
	    float uOut = valueADCUout * 5.0/1024 / voltageDivider;
	    float uSp = valueADCUsp * 5.0/1024 / voltageDivider;
	
	    //error, the input in the controler
	    float error = uSp - uOut;
	
	    //***controler
	    // 1. Define static variables to hold history (only initialized once)
	    // e = error, u = output (command)
	    // 1 means k-1, 2 means k-2, etc.
	    static float e1 = 0, e2 = 0, e3 = 0, e4 = 0;
	    static float u1 = 0, u2 = 0, u3 = 0, u4 = 0;
	
	    // 2. Calculate current error
	    // Note: Check your specific file for the exact names of setpoint and feedback variables.
	    // Based on typical templates, they might be 'uSp' and 'Vmeas' or similar.
	    error = uSp - uOut;
	
	    // 3. Calculate the Recurrence Equation
	    // We use the coefficients derived from your image
	    float command = 3.119 * u1 - 3.604 * u2 + 1.829 * u3 - 0.3442 * u4
	                    + 0.01051 * error - 0.03389 * e1 + 0.04183 * e2 - 0.02333 * e3 + 0.004939 * e4;
	
	    // 4. Update the history for the next step (Shifting)
	    // IMPORTANT: Shift from oldest to newest to avoid overwriting data
	    e4 = e3;
	    e3 = e2;
	    e2 = e1;
	    e1 = error;
	
	    u4 = u3;
	    u3 = u2;
	    u2 = u1;
	    u1 = command;
	    //***controler
	
		command = command * 100;
	    //limit the command between 0% and 100% duty cycle
	    float command_lim = MIN(100, MAX(command, 0)); //percent
	
	    //write command to timer
	    OCR2B =(uint8_t) (command_lim*OCR2A/100);
	    DEBUG_PORT = OCR2B;
	
	}
	
	void init_ADC(){
	    ADMUX = 0b01000000; //Referința - AVCC, Interrupt enable
	    ADCSRA= 0b10001111; //Activare ADC; Prescaler = 128;
	}
	
	
	
	void setup()
	{
	    //global variable initialization
	    num = 0;
	    adcResult[0] = 0;
	    adcResult[1] = 0;
	    filteringFactor = 0.7;
	    voltageDivider = 0.1;
	
	    DDRA &= ~(1<<0); //PA0 input
	    DDRA &= ~(1<<1); //PA1 input
	    DDRD |= 1<<3; //PD3 output (OC2B)
	
	    //Interrupt setup by Timer0
	    TCCR0A = 0b00000010; //CTC mode
	    TCCR0B = 0b00000011; //prescaler 64
	    TIMSK0 |= 1<<0;
	    OCR0A = 82; //800Hz -> 155, 1200Hz -> 103, 1500Hz -> 82
	
	    //PWM output
	    TCCR2A = 0b00100011; //Fast PWM, OCRA top, Output OCRB active, non inverting
	    TCCR2B = 0b00001100; //prescaler 64
	    OCR2A = 82; //800Hz -> 155, 1200Hz -> 103, 1500Hz -> 82
	    OCR2B = 0;
	
	    init_ADC();
	    //start first ADC conversion
	    readADC_it(0);
	}
	
	void loop()
	{
	    //loop is empty, cyclic tasks are performed in interrupt rutines
	}
	


};