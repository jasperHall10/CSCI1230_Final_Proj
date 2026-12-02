#include "lsystem.h"
#include <random>
#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <iostream>

lsystem::lsystem() {
}

namespace {

//Symbols: F = draw a segment, A = growing bud (draws nothing until rewritten),
//+ - = yaw, & ^ = pitch, [ ] = start/end a side branch
//Several options per symbol is what makes this stochastic
RuleSet defaultRules() {
    RuleSet rules;
    rules['A'] = {
        {0.40f, "F[&+A][&-A]"},        // fork: two side branches, main stem ends
        {0.175f, "F[&+A]A"},            // one branch to the left, stem continues
        {0.175f, "F[&-A]A"},            // one branch to the right, stem continues
        {0.15f, "FA"},                 // just grow (gaps look natural)
        {0.10f, "F[&+A][&-A][&A]"}     // three-way fork
    };
    return rules;
}

/**
 * @brief Function that takes in the axiom, and the rules (stochastic process for how the tree branches)
 * and produces an instruction string that the turtle will traverse through
 */
std::string expand(const std::string &axiom, const RuleSet &rules, int iterations, int maxSegments, std::mt19937 &rng) {
    std::uniform_real_distribution<float> dist = std::uniform_real_distribution<float>(0.0f, 1.0f);
    //the starting string letter
    std::string current = axiom;

    //for every iteration
    for (int i = 0; i < iterations; ++i) {
        //the next string replacing the current string
        std::string next;

        //for every character in the current string
        for (char c: current) {

            //in the ruleset find the map from the char to its rules
            auto kvpair = rules.find(c);

            //if the character does not exist as a key in the ruleset
            if (kvpair == rules.end()) {            // no rule (like '+', '[') -> copy unchanged
                next += c;
                continue;
            }

            std::vector<Rule> charRules = kvpair->second;

            //random probability between 0 and 1
            float randomProb = dist(rng);

            //probability accumulator
            float acc = 0.0f;

            //default to last rule in the ruleset
            std::string chosen = charRules.back().successor;

            //loop through all the rules for this char
            for (const Rule &rule: charRules) {
                acc = acc + rule.probability;

                //if the accumulated probability is greater than the random
                //probability threshold
                if (randomProb < acc) {
                    chosen = rule.successor;
                    break;
                }
            }

            next = next + chosen;
        }

        int drawn = (int)std::count_if(next.begin(), next.end(), [](char ch) { return ch == 'F' || ch == 'A'; });

        if (drawn > maxSegments) {
            break;
        }

        current = next;
    }

    // Remaining buds become short final twigs, so every branch ends in a real segment.
    std::replace(current.begin(), current.end(), 'A', 'F');

    return current;
}


//turtle position + a 3-axis frame so it can turn in full 3D.
//Essentially keeps track of where it is in the tree (thickness of branches, position, direction, etc.)
struct Turtle {
    glm::vec3 pos;
    glm::vec3 heading;  // forward direction
    glm::vec3 left;     // sideways direction
    glm::vec3 up;       // third axis, perpendicular to both
    float radius;       // current thickness
    float step;         // current segment length
    int   depth;        // how many [ we are nested inside
};

// Rotate the whole frame around an axis
// used when the turtles directions need to be rotated because of a rotation in the tree branching
void rotateTurtle(Turtle &t, const glm::vec3 &axis, float degrees) {
    glm::mat3 R = glm::mat3(glm::rotate(glm::mat4(1.f), glm::radians(degrees), axis));
    t.heading = glm::normalize(R * t.heading);
    t.left    = glm::normalize(R * t.left);
    t.up      = glm::normalize(R * t.up);
}

}

/**
 * @brief helper function for computing angle variations
 * @return
 */
float lsystem::applyJitter(float base, float jitterAmount, std::uniform_real_distribution<float> &signedUnit, std::mt19937 &rng) {
    //.5 * a number [-1, 1]
    float randomOffset = jitterAmount * signedUnit(rng);
    //adjusts base by a random amount
    return base * (1.0f + randomOffset);
}

/**
 * @brief This is the high level function that generates the L-system for one tree.
 * It takes in the L-system parameters and generates an instruction string and then walks
 * a turtle along this instruction string defining where there should be branches and leaves
 * and the characteristics of those branches and leaves
 * @return
 */
LSystemResult lsystem::generate(LSystemParams &p) {
    //random num generator based off of tree's seed
    std::mt19937 rng = std::mt19937(p.seed);

    std::uniform_real_distribution stdUniformDist = std::uniform_real_distribution<float>(0.0f, 1.0f);
    std::uniform_real_distribution signedUniformDist = std::uniform_real_distribution<float>(-1.0f, 1.0f);

    //use axiom and rules to generate the instruction string:

    //1/3 chance of "FFAFA" (branch from the trunk), 2/3 chance of "FFFA"
    if (stdUniformDist(rng) < 1.0f / 3.0f) {
        p.axiom = "FFAFA";
    } else {
        p.axiom = "FFFA";
    }

    // iterations (amount of branching): 5, 6, 7 or 8, equal probability
    // std::uniform_int_distribution is inclusive on both ends
    std::uniform_int_distribution<int> iterDist(5, 8);
    p.iterations = iterDist(rng);

    //set tropism to one of five values with equal probability
    const float tropismOptions[5] = {-0.10f, -0.05f, -0.05f, 0.0f, 0.05f};
    std::uniform_int_distribution<int> tropismDist(0, 4);
    p.tropism = tropismOptions[tropismDist(rng)];

    std::string instructionString = expand(p.axiom, defaultRules(), p.iterations, p.maxSegments, rng);

    //for debugging purposes:
    // std::cout << instructionString << std::endl;

    //traverse through the instruction string
    LSystemResult result;
    std::vector<Turtle> stack;

    //start with a turtle pointing up, sitting at the origin
    Turtle turtle = Turtle{glm::vec3(0.f), glm::vec3(0, 1, 0), glm::vec3(-1, 0, 0),
                      glm::vec3(0, 0, 1), p.startRadius, p.stepLength, 0};

    //compute angle variation
    float angle = applyJitter(p.angle, p.angleJitter, signedUniformDist, rng);

    //iterate through the instruction string
    for (int i = 0; i < instructionString.size(); ++i) {
        if (i >= p.maxSegments) {
            break;
        }

        //switch based on char in instruction string
        switch (instructionString[i]) {
            case 'F': {
                //random small bends in two directions
                rotateTurtle(turtle, turtle.up, p.wobble * signedUniformDist(rng));
                rotateTurtle(turtle, turtle.left, p.wobble * signedUniformDist(rng));

                //nudge heading up
                turtle.heading = glm::normalize(turtle.heading + p.tropism * glm::vec3(0, 1, 0));
                turtle.up = glm::normalize(glm::cross(turtle.heading, turtle.left));
                turtle.left = glm::cross(turtle.up, turtle.heading);

                //compute random length to move forward
                float length = turtle.step * (1.0f + p.lengthJitter * signedUniformDist(rng));
                //extend the end to be the position plus length in the direction the turtle is heading
                glm::vec3 end = turtle.pos + turtle.heading * length;

                //compute if this is a tip of a branch
                int nextIndex = i + 1;
                bool isTip = false;

                if (nextIndex >= instructionString.size() || instructionString[nextIndex] == ']') {
                    isTip = true;
                }

                //add the segment to the LSystemResult
                result.segments.push_back(Segment{turtle.pos, end, turtle.radius, isTip});

                //if there should be a leaf
                if (isTip && stdUniformDist(rng) < p.leafChance) {

                    //generate random number betwen 0.5 and 1.5
                    //to be used to multiply leaf size by
                    float leafSizeMultiplier = 1.0f + 0.5f * signedUniformDist(rng);

                    //add the leaf to the LSystemResult
                    result.leaves.push_back(Leaf{end, turtle.heading, p.leafSize * leafSizeMultiplier});
                }

                //now set turtle to be at the end of the segment
                turtle.pos = end;

                //thin out the radius of the turtle so that the next segment is thinner
                turtle.radius = std::max(turtle.radius * p.taper, p.minRadius);
                break;
            }

            //yaw adjustment cases
            case '+': {
                rotateTurtle(turtle, turtle.up, applyJitter(p.angle, p.angleJitter, signedUniformDist, rng));
                break;
            }
            case '-': {
                rotateTurtle(turtle, turtle.up, -applyJitter(p.angle, p.angleJitter, signedUniformDist, rng));
                break;
            }

            //pitch adjustment cases
            case '&': {
                rotateTurtle(turtle, turtle.left, applyJitter(p.angle, p.angleJitter, signedUniformDist, rng));
                break;
            }
            case '^': {
                rotateTurtle(turtle, turtle.left, -applyJitter(p.angle, p.angleJitter, signedUniformDist, rng));
                break;
            }

            case '[': {
                //check for max branching
                if (turtle.depth >= p.maxDepth) {
                    int nest = 1;

                    //iterating i until we reach the character after this branch
                    //because we are skipping a branch because we are at the max
                    while (nest > 0 && ++i < instructionString.size()) {
                        if (instructionString[i] == '[') {
                            nest = nest + 1;
                        } else if (instructionString[i] == ']') {
                            nest = nest - 1;
                        }
                    }
                    break;
                }

                //saving current turtle so when we reach other bracket we can resume from that turtle state
                stack.push_back(turtle);

                //updating the turtle now that we are branching
                turtle.depth = turtle.depth + 1;
                turtle.step = turtle.step * p.lengthDecay;
                turtle.radius = turtle.radius * p.branchRadiusDecay;
                //random angle for the new branch
                rotateTurtle(turtle, turtle.heading, stdUniformDist(rng) * 360.f);
                break;
            }

            case ']': {
                if (!stack.empty()) {
                    //rewind to turtle state before branching
                    turtle = stack.back();
                    stack.pop_back();
                }
                break;
            }

            }
        }


        //normalize
        float maxY = 0.0f;
        for (const Segment &seg : result.segments) {
            maxY = std::max(maxY, std::max(seg.start.y, seg.end.y));
        }

        if (maxY > 1e-4f) {
            float k = 1.0f/maxY;

            //readjust height for segments
            for (Segment &seg : result.segments) {
                seg.start =  seg.start * k;
                seg.end = seg.end * k;
                seg.radius = seg.radius * k;
            }

            //readjust height for leaves
            for (Leaf &l : result.leaves) {
                l.pos = l.pos * k;
                l.size = l.size * k;
            }
        }

        return result;
}

/**
 * @brief This function returns the CTM of a particular branch that is passed in
 */
glm::mat4 lsystem::segmentToMatrix(const Segment &s) {
    glm::vec3 dir = s.end - s.start;
    float len = glm::length(dir);

    dir = dir/len;
    glm::vec3 mid = 0.5f * (s.start + s.end);

    glm::mat4 R = glm::mat4(1.0f);
    glm::vec3 axis = glm::cross(glm::vec3(0, 1, 0), dir);
    float axisLen = glm::length(axis);
    if (axisLen > 1e-6f) {
        R = glm::rotate(glm::mat4(1.f), std::acos(glm::clamp(dir.y, -1.f, 1.f)), axis / axisLen);
    } else if (dir.y < 0.f) {
        R = glm::rotate(glm::mat4(1.f), glm::pi<float>(), glm::vec3(1, 0, 0));
    }

    return glm::translate(glm::mat4(1.f), mid) * R *
           glm::scale(glm::mat4(1.f), glm::vec3(2.f * s.radius, len * 1.05f, 2.f * s.radius));
}

/**
 * @brief This function populates the CTMs for both cones that make up a leaf
 */
void lsystem::leafMatrices(const Leaf &l, float rollRadians, glm::mat4 &up, glm::mat4 &down) {
    //rotation turning +y into the branch heading (same logic as the segments)
    glm::mat4 R(1.f);
    glm::vec3 axis = glm::cross(glm::vec3(0, 1, 0), l.heading);
    float axisLen = glm::length(axis);
    if (axisLen > 1e-6f) {
        R = glm::rotate(glm::mat4(1.f), std::acos(glm::clamp(l.heading.y, -1.f, 1.f)), axis / axisLen);
    }

    float L = l.size;          // total leaf length
    float w = 0.45f * L;       // leaf width
    float th = 0.04f * L;      // thickness: paper thin

    //common frame: attach at the branch tip, spin randomly, tilt away from the stem,
    //then move up half a leaf so the bottom apex sits on the tip.
    glm::mat4 frame = glm::translate(glm::mat4(1.f), l.pos) * R *
                      glm::rotate(glm::mat4(1.f), rollRadians, glm::vec3(0, 1, 0)) *
                      glm::rotate(glm::mat4(1.f), 0.6f, glm::vec3(1, 0, 0)) *
                      glm::translate(glm::mat4(1.f), glm::vec3(0, 0.5f * L, 0));

    //upper half: cone with its base at the middle and apex pointing out
    up = frame * glm::translate(glm::mat4(1.f), glm::vec3(0, 0.25f * L, 0)) *
         glm::scale(glm::mat4(1.f), glm::vec3(w, 0.5f * L, th));

    //lower half: the same cone flipped, base at the middle and apex at the stem
    down = frame * glm::translate(glm::mat4(1.f), glm::vec3(0, -0.25f * L, 0)) *
           glm::rotate(glm::mat4(1.f), glm::pi<float>(), glm::vec3(1, 0, 0)) *
           glm::scale(glm::mat4(1.f), glm::vec3(w, 0.5f * L, th));
}
