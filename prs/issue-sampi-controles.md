Title: Only the first controller is registered, so local split screen can't be used with a second controller

The PC version of the game has local split screen (in a loaded farm: menu > options > multiplayer section), but with SAMPI-NX v1.0 a second controller is never seen by the game.

AfterGameInitialize in runtime/SmapiNx.Boot/Program.cs registers pad 0 with GamePad.AddDevice(0), because SDL doesn't send CONTROLLERDEVICEADDED for pads present at start-up. The other ones are never added. My boot log shows "sdl joysticks 8" and "gamepads registered: 1".

There is a side effect too: with a single registered pad, pressing + in the "press start to join" screen moves player 1's own controller to the new screen (LocalCoopJoinMenu sets the main instance's index to -1).

Suggested fix: also call AddDevice for pads 1 to 3 when SDL_IsGameController says yes.
