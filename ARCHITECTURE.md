i am wiriting it during coding so few things can get missed or displaced so i try keep it clean.
it's kind of devNotes i leaving for me or anyone visiting it

- i also leaving comments in code for better understanding of the logic and flow of the code
- here is just abstracted version of architecture and flow of the code

## lantern struct idea
imagine lantern - it has parts just like these points
- it is rectangle if you see in matter of rendering
- so to render it we just had to render the rectangle and position it
- it gonna give freedom to render so many lantern independently

but there's no code struct okay? it is object and it behave same ways

## how i handeling the lantern out of window problem?
idea is preety simple **don't track coordinate track the rectangle**
as soon no rectangle found inside the window then it is out of window and we can stop rendering it

DEV TIP by me: don't kill it, instead return -2 or any code so later dev decides wether to deconstruct it or not, because it can be used for other things like lanterns in the background or something else.

## last write
as usual i didn;t write during code - comments are there all over..
if any bug came it can be mostly about nextFrame() or draw() function, so check them first..
for now both in perfect condition and working fine, but if any bug came then check them first.

NOTE: system is 0-index based and positionHelper is converting it to 1-index based for better understanding of the position of lanterns in the window.

## DEVELOPMENT TIP
focus on only two places - nextFrame() and draw() function, because they are the main logic of the code.

everything other is just variable and helper methods to make it easy to use and understand.