## Project 6: Final Project Gear Up

I implemented Particle Systems to simulate rain (60 points) and L-systems to generate realistic-looking tree geometry (40 points). 

### Test Cases

#### Particle Systems (Rain):

Rain on multiple scenes in realtime:

https://github.com/user-attachments/assets/d6ba21ca-f2d1-4217-830c-f5d48f751ea0

https://github.com/user-attachments/assets/28e02d0b-b8c3-40da-a34e-66d1c3014f9b

Testing interactions between rain and scene geometry (if rain is closer than object it should be shown blended with object
and if rain is farther than object then object should obstruct the rain):

https://github.com/user-attachments/assets/8830a31d-17c7-4996-8cf2-e4f8a29af7ee

Testing toggling rain feature on and off:

https://github.com/user-attachments/assets/69236119-62ae-4310-899d-2795bf69499f

Testing different values for the rain intensity slider:

https://github.com/user-attachments/assets/dcb5557b-c6d0-4c4a-8777-fd189e58e690


#### L-Systems (Tree Geometry):

Testing realtime movement with lots of L-system geometry:

https://github.com/user-attachments/assets/cc189f13-1139-4a90-a16f-e64962bf8e2e

Testing lots of L-system geometry with rain:

https://github.com/user-attachments/assets/74665fe1-670f-4cd3-a776-b3f5ae2cd36e

##### Testing Different parameters for L-systems 
Note: These are the parameters that are varied to produce randomness across trees (iterations, initial axiom, and tropism). There are other tunable parameters for the L-systems (e.g. angles for branching, radius of branches, taper of radius for branches, etc.) but those are constant across trees.

Different tree outputs both with axiom "FFFA" and tropism 0.0f with 5 iterations vs. with 8 iterations (more iterations should mean more branching because the instruction string is allowed to expand for more iterations):

5 iterations:

https://github.com/user-attachments/assets/47f57efb-dc09-4491-9350-bf9d5bb3342d

8 iterations:

https://github.com/user-attachments/assets/e1ca3f7c-ee6c-4ee4-a299-67e141d07639

Different tree outputs both with 5 iterations and tropism 0.0f with axiom "FFFA" vs. with axiom "FFAFA" (in the rule set, an 'F' means a trunk segment, whereas an 'A' means that we branch according to a set of branching rules each with a probability so a tree with a starting axiom "FFFA" should have a long trunk with one main branch at the top whereas a tree with starting axiom "FFAFA" should have a branch outwards at some point in its trunk as well as at the top of its trunk):

"FFFA" axiom:

https://github.com/user-attachments/assets/4ae51379-9eba-4561-8817-a761bd311154


"FFAFA" axiom:

https://github.com/user-attachments/assets/f80178be-e67f-4d5f-9056-4dbc0c091240


Different tree outputs both with 8 iterations and axiom "FFAFA" with tropism -0.10f vs. with tropism 0.05f (tropism is added to the direction of the turtle's heading direction on every change of segment, so if it is negative it will tend to push the turtle's heading direction downwards leading to a drooping effect and if it is positive the tree will appear more upright). Larger iterations and "FFAFA" axiom chosen to show effect:

Tropism -0.10f:

https://github.com/user-attachments/assets/92201131-3c7d-457c-bc5d-9b493f282bd6

Tropism 0.05f:

https://github.com/user-attachments/assets/fa9c3d68-cd6a-4192-bdc0-2ad8705b8172

Different tree outputs with different overall random seeds (each will have a semi-random tropism between -0.10f and 0.05f, iterations between 5 and 8, and axiom of either "FFFA" or "FFAFA"):

https://github.com/user-attachments/assets/df32af95-1fcc-489d-a803-c2bca730270d

https://github.com/user-attachments/assets/dd77f420-b048-4e35-8254-79e12940188c


### Design Choices

#### Particle Systems (rain):

UI controls and overall design:
- My overall design for particles systems was to create a separate rain shader program (with its own vertex shader rain.vert and fragment shader rain.frag) whose rendering can be toggled on and off by a UI button.
- Additionally, there is a rain intensity slider that ranges from 0 to 100% that changes the m_activeDrops variable so that when the rain drops are rendered, only that percentage of the maximum amount of raindrops are set to active. Therefore, a low rain intensity looks like a drizzle and a high rain intensity looks like a downpour.

Design details:
- In realtime.cpp in the initializeRain() function, I set up the two VBOs and VAOs that the rain shader program uses. Each vertex is one corner of the unit quad that makes up a rain drop. Thus, the first VBO has eight elements (the coords of each corner of the quad) and the corresponding VAO has one attribute of length two representing the attribute of the corner. The second VBO holds a random seed for each raindrop so it has one element and its corresponding attribute 1 has a divisor of 1 so that one random seed is used per instance (where an instance is 4 vertices). That way, when glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, m_activeDrops) is called in drawRain() it uses the same random seed for all 4 vertices for each raindrop. initializeRain() also sets up the raindrop texture which is stored in resources/images/raindrop.png and was generated with a python script. initialiazeRain() is called at the end of initializeScene().
- In realtime.cpp in the drawRain() function, I send the necessary information to the GPU (e.g. camera information, time, the rain drop texture, etc.) so that the vertex and fragment shader can use them. Then the necessary gl functions are called to render the raindrops.
- In the vertex shader in rain.vert, the current time is used to set the correct location of the rain drop and the rain drop's random seed is used to determine its speed, size, and brightness. The camera information is used to achieve billboarding so that the rain drop always faces the camera and is used to make sure that we only render rain drops in a certain bounding box around the camera.
- In the fragment shader in rain.frag, the texture is indexed into to produce the correct color.
- In realtime.h I define some tunable constant parameters that the rain implementation uses such as the size of the bounding box around the camera that rain will appear, the base size of the rain drops, and speed they fall, etc.

#### L-Systems (trees):

Overall design:
- I decided against using UI controls for L-systems and opted rather to use logic that parses scene files for specific markers (cubes with specific shininess) and then creates L-system trees (collections of cylinders and cones representing branches and leaves) instead of these markers, adding them to the scene's geometry. That way when rendering happens, the L-systems are a part of the scene geometry and are rendered with all the other parts of the scene.

Design details:
- In realtime.cpp in the initializeScene() function the addTrees() function is called to parse the scene file and add L-system-generated geometry to the scene (replacing the cube placeholders). Specifically, for every tree marker found in the scene file, addTrees() calls the generate() function from lsystem.cpp to generate a semi-random L-system. It then iterates through all the branches and leaves in that L-system and adds the correct shape type (cylinder or cone) calling the segmentToMatrix and leafMatrices functions to get the correct CTM for each branch and leaf and calling the addShape() helper function, also in realtime.cpp.
- In lsystem.h, there are structs representing Segment (branch) and Leaf and an LSystemResult struct which has lists of these Segments and Leafs. Furthermore, there is a large LSystemParams struct that defines the global/default parameters for the L-system (e.g. stepLength or how long each branch is, angle of how much each turn in the tree turns by, etc.).
- In lsystem.cpp, the expand() function takes in an axiom, a number of iterations, and a rule set and generates the instruction string that defines the tree. This happens according to the rule set where an "F" indicates a straight branch segment and an "A" indicates a branching action of some kind with different probabilities associated with each branching action. The generate() function takes in a set of Lsystem params and changes them semi-randomly (1/3 chance the default axiom is changed to "FFAFA" instead of "FFFA", etc.) and calls expand() with the axiom and number of iterations chosen to generate an instruction string. Then, using a turtle which is defined in a struct in lsystem.cpp which keeps track of the state of where we are in the tree (position, direction of movement, radius of branches, etc.), the function iterates through the instruction string adjusting the turtle according to the different instructions and adding to the branches and leaves of the LSystemResult based on the turtle's current state as it walks up the tree. It also uses a stack so that it can restore the state before branching to start the other branch. It therefore returns an LSystemResult that is then used to add real primitive geometry to the scene in addTrees().


### Collaboration/References

- For Particle systems, I referenced the following source: https://learnopengl.com/In-Practice/2D-Game/Particles
- For L-Systems, I referenced the following source: https://algorithmicbotany.org/papers/abop/abop-ch1.pdf

I used ChatGPT/Claude for the following purposes:
- To break down the sources I referenced and help me conceptually understand the approaches those sources suggest
- To help come up with implementation plans for both features (overall structure, structs, global variables in realtime.h)
- To help generate most of the code in rain.vert, to help find settings for rain rendering in drawRain(), to help generate the placeholder framework for parsing scene files for L-systems used in addTrees(), to help generate most of the code in segmentToMatrix() and leafMatrices() in lsystems.cpp, to help generate code for parsing through the instruction string in generate() especially for working with the stack
- To create starting values for the many parameters for both features (which I then adjusted through testing) such as in the rain global variables in realtime.h, LSystemParams, the tree material in addTrees(), and the rule set in lsystems.cpp
- To generate example scene files for testing L-systems
  
### Known Bugs

N/A

### Extra Credit

N/A
