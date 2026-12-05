#ifndef PARKWISE_UI_H
#define PARKWISE_UI_H

class ParkingLot;

// Run the interactive terminal until EXIT or end-of-input.
// main.cpp is responsible for loading and saving the parking state.
void runMenu(ParkingLot& lot);

#endif
