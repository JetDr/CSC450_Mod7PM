/*
Name: Andrew M
Date:07-27-2025
Program: Concurrency and Synchronization
Description: This program demonstrates a simple game loop and a logger that runs in separate threads.
The game loop simulates a game running at 20 frames per second, while the logger waits for the game to finish and then logs messages in reverse order.
It uses mutexes and condition variables to safely share state between threads.
It also includes error handling for thread operations and input reading.
Pseudocode:
1. Shared Game State:
   - Keeps track of whether the game is over.
   - Lets both threads talk to each other safely using a mutex and condition variable.
2. Game Loop Thread (GameTimer):
   - Pretends to run a game that ticks 20 times (like 20 frames).
   - For each tick, it prints out the frame number.
   - It paces itself to run around 20 frames per second (so, every 50ms).
   - Once it's done, it lets the other thread know the game is finished.
3. Logger Thread (ShutdownLogger):
   - Waits for the game to end.
   - If the game doesn't finish in 5 seconds, it gives up and exits early.
   - If the game *does* finish, it starts logging messages from 20 down to 0.
   - It adds a short pause between logs to simulate slow buffer flushing.
   - Finally, it prints that the logger is done.
4. Main Function:
   - Sets everything up.
   - Starts both threads: the game and the logger.
   - Waits until both are done.
   - Then prints a final "Completed" message.
*/

#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <string>
#include <chrono>
#include <sstream>
#include <limits>

using namespace std;
using namespace chrono;

// Helper function to safely read a string with a maximum length
string getLimitedStringInput(size_t maxLen = 256) {
    string input;
    if (!getline(cin, input)) {
        throw runtime_error("Failed to read input.");
    }
    if (input.length() > maxLen) {
        input = input.substr(0, maxLen);
    }
    return input;
}

// Global mutex for thread-safe console output
mutex coutMutex;
void bufferedPrint(const string& msg) {
    lock_guard<mutex> lock(coutMutex);
    cout << msg << endl;
}

// Thread-safe flag and sync mechanism for coordinating threads
class GameState {
private:
    bool gameEnded = false;
    mutex mtx;
    condition_variable cv;

public:
    // Notifies waiting threads that the game has ended
    void signalGameEnd() {
        lock_guard<mutex> lock(mtx);
        gameEnded = true;
        cv.notify_one();
    }

    // Adds a timeout fallback to prevent waiting forever
    bool waitForGameEnd(milliseconds timeout = 5000ms) {
        unique_lock<mutex> lock(mtx);
        return cv.wait_for(lock, timeout, [&]() { return gameEnded; });
    }
};

// Simulates the main game loop with a consistent tick rate
void GameTimer(GameState& state) {
    try {
        ostringstream buffer;
        steady_clock::time_point start = steady_clock::now();

        for (int i = 0; i <= 20; ++i) {
            buffer.str("");  // Reset buffer
            buffer << "[Tick] Frame: " << i;
            bufferedPrint(buffer.str());

            steady_clock::time_point nextFrame = start + milliseconds(50 * (i + 1));
            this_thread::sleep_until(nextFrame);
        }

        bufferedPrint("[Tick] Game loop finished.\n");
        state.signalGameEnd();
    } catch (const exception& ex) {
        bufferedPrint(string("[GameTimer ERROR] ") + ex.what());
    } catch (...) {
        bufferedPrint("[GameTimer ERROR] Unknown exception.");
    }
}

// Simulate a post-game log writer with timeout check
void ShutdownLogger(GameState& state) {
    try {
        bool gameEnded = state.waitForGameEnd();

        if (!gameEnded) {
            bufferedPrint("[Logger] Timeout waiting for game to end. Exiting logger early.");
            return;
        }

        ostringstream buffer;

        for (int i = 20; i >= 0; --i) {
            buffer.str("");  
            buffer << "[Logger] Flushing buffer chunk: " << i;
            bufferedPrint(buffer.str());
            this_thread::sleep_for(50ms);
        }

        bufferedPrint("[Logger] Shutdown complete.\n");
    } catch (const exception& ex) {
        bufferedPrint(string("[Logger ERROR] ") + ex.what());
    } catch (...) {
        bufferedPrint("[Logger ERROR] Unknown exception.");
    }
}

// Main function
int main() {
    GameState state;

    // Start both threads. Logger will wait until game thread ends.
    thread gameThread(GameTimer, ref(state));
    thread loggerThread(ShutdownLogger, ref(state));

    gameThread.join();
    loggerThread.join();

    bufferedPrint("\n[System] All threads completed.\n");
    return 0;
}
