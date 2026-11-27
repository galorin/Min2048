# Min2048
Reworking of the game 2048

This is a learning project to both get to grips with C++23 and to de-AI my mind. This is the lib from a bigger project where I will eventually be putting a Godot frontend on to this, as well as extracting the frontend from the model. At the time of writing it's a monolithic C++ file, and this is a bad thing.

Build instructions
mkdir build
cd build
cmake ..
make

Play instructions
Standard WASD movement, undos are earned at each new power, e.g. 4, 8, 16 max of 5 to prevent undo scumming. Game ends when you hit 2048. What's the lowest score or number of moves to reach it? Work in progress.
