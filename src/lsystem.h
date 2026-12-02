#ifndef LSYSTEM_H
#define LSYSTEM_H

#include <string>
#include <vector>
#include <map>
#include <glm/glm.hpp>
#include <random>
#include <algorithm>

//one weighted option for rewriting a symbol. Probabilities for one symbol should sum to 1
struct Rule {
    float probability;
    std::string successor;
};

//maps a symbol (like 'F') to its list of possible rewrites.
using RuleSet = std::map<char, std::vector<Rule>>;

//one piece of branch
struct Segment {
    glm::vec3 start;   // where the segment begins (tree-local space)
    glm::vec3 end;     // where it ends
    float radius;      // thickness at the start
    bool isTip;        // true if nothing grows after it (gets a cone)
};

//one leaf: just a position and which way the branch was pointing
struct Leaf {
    glm::vec3 pos;
    glm::vec3 heading;
    float size;
};

//tunable params for the L-system
struct LSystemParams {
    std::string axiom = "FFFA";    // default Sstarting string
    int   iterations   = 5;     // how many rewrite passes (keep <= 5)
    unsigned seed      = 1;  // change for a different tree

    float angle        = 35.f;  // base turn angle in degrees
    float angleJitter  = 0.5f;  // 0.5 = angles vary by +/-50%
    float wobble = 10.f; //random bend at every segment
    float tropism = -0.2f; //>0 pulls branches upwards

    float stepLength   = 1.0f;  // length of one F in the trunk
    float lengthJitter = 0.3f;  // lengths vary by +/-30%
    float lengthDecay  = 0.8f;  // each branch level is 80% as long as its parent

    float startRadius  = 0.15f; // trunk thickness
    float taper        = 0.92f; // radius multiplier per segment
    float branchRadiusDecay = 0.7f; //radius multiplier for split off branch
    float minRadius = 0.015f;

    int   maxDepth     = 40;     // MAX BRANCH NESTING: deeper branches are skipped
    int   maxSegments  = 500;   // HARD CAP on total segments
    float leafChance   = 0.40f; // chance a tip gets a leaf (0 = bare, dead branch)
    float leafSize = 0.3f;
};

//struct to hold full l system for one tree (branches and leaves)
struct LSystemResult {
    std::vector<Segment> segments;
    std::vector<Leaf> leaves;
};

class lsystem
{
private:
    static float applyJitter(float base, float jitterAmount, std::uniform_real_distribution<float> &signedUnit, std::mt19937 &rng);
public:
    lsystem();
    static LSystemResult generate(LSystemParams &p);          // expand + interpret
    static glm::mat4 segmentToMatrix(const Segment &s);             // cylinder/cone placement
    // static glm::mat4 leafToMatrix(const Leaf &l, float rollRadians);// flattened sphere placement
    static void leafMatrices(const Leaf &l, float rollRadians, glm::mat4 &up, glm::mat4 &down);
};

#endif // LSYSTEM_H
