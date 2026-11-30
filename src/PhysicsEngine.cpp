#include "PhysicsEngine.h"
#include "Global.h"

using namespace Ekul;

float getDistance(SDL_Point point1, SDL_Point point2);

/// @brief Creates a contract between two physicsObjects
/// @param physicsObject1 
/// @param physicsObject2 
Contract::Contract(PhysicsObject* physicsObject1, PhysicsObject* physicsObject2)
{
    mPhysicsObject1 = physicsObject1;
    mPhysicsObject2 = physicsObject2;

    mIsBoundContract = false;
}

/// @brief Creates a boundContract - A contract with one phpysicsObject which is colliding with one of the physicsEngine's bounds
/// @param physicsObject1 
Contract::Contract(PhysicsObject* physicsObject1)
{
    mPhysicsObject1 = physicsObject1;
    mPhysicsObject2 = nullptr;
    
    mIsBoundContract = true;
}

/// @brief PhysicsEngine Constructor
PhysicsEngine::PhysicsEngine()
{
    mGravity = 0;

    // Set boundries:
    mLowerBound = std::numeric_limits<int>::max();
    mUpperBound = std::numeric_limits<int>::min();
    mRightBound = std::numeric_limits<int>::max();
    mLeftBound = std::numeric_limits<int>::min();
}

/// @brief Creates a new physicsObject, and stores a pointer to it in physics engine
/// @param physicsObject The new physicsObject will be a copy of this one
/// @return Returns a pointer to the new physcisObject
PhysicsObject* PhysicsEngine::newPhysicsObject(PhysicsObject physicsObject)
{
    mPhysicsObjects.push_back(new PhysicsObject(physicsObject));

    return mPhysicsObjects[mPhysicsObjects.size() - 1];
}

/// @brief PhysicsEngine destructor - just calls PhysicsEngine::free()
PhysicsEngine::~PhysicsEngine()
{
    free();
}

/// @brief Deletes the physicsObject at the given address if it is in physicsEngine
/// @param physicsObject A pointer to the physicsObject to be deleted
/// @return Returns true if it found the physicsObject in itself, and deleted it - If it didin't find it, it returns false and does nothing.
bool PhysicsEngine::deletePhysicsObject(PhysicsObject* physicsObject)
{
    printf("Delete Physics Object\n");
    for (int i = 0; i < (int)mPhysicsObjects.size(); i++)
    {
        if (mPhysicsObjects[i] == physicsObject)
        {
            std::swap(mPhysicsObjects[i], mPhysicsObjects.back());
            mPhysicsObjects.pop_back();
            return true;
        }
    }
    return false;
}

/// @brief Applies some velocities, like gravity, and then moves all the physicsObjects around based on their velocities
void PhysicsEngine::applyVelocities()
{
    // Loop through physicsObjects, and apply velocities to them:
    for (int i = 0; i < (int)mPhysicsObjects.size(); i++)
    {
        mPhysicsObjects[i]->changeVelocity(0, mGravity);

        mPhysicsObjects[i]->applyVelocity();
    }

    // Create and resolve contracts:
    std::vector<Contract> contracts = createContracts();
    resolveContracts(contracts);
}

/// @brief Tests if two physicsObjects are colliding - But assumes they are both right side up/at angle 0
/// @param physicsObject1 
/// @param physicsObject2 
/// @return Returns true if they are colliding, false otherwise
bool PhysicsEngine::isCollisionNoAngle(PhysicsObject* physicsObject1, PhysicsObject* physicsObject2)
{

    Point_f     pos1    = physicsObject1->getCenterPos();
    int         width1  = physicsObject1->getWidth();
    int         height1 = physicsObject1->getHeight();

    Point_f     pos2    = physicsObject2->getCenterPos();
    int         width2  = physicsObject2->getWidth();
    int         height2 = physicsObject2->getHeight();

    int obj1_top    = pos1.y - height1 / 2.0f;
    int obj1_bottom = pos1.y + height1 / 2.0f;
    int obj1_right  = pos1.x + width1 / 2.0f;
    int obj1_left   = pos1.x - width1 / 2.0f;
    
    int obj2_top    = pos2.y - height2 / 2.0f;
    int obj2_bottom = pos2.y + height2 / 2.0f;
    int obj2_right  = pos2.x + width2 / 2.0f;
    int obj2_left   = pos2.x - width2 / 2.0f;

    if (obj1_left >= obj2_right ||
        obj1_right <= obj2_left ||
        obj1_top >= obj2_bottom ||
        obj1_bottom <= obj2_top)
    {
        return false;
    }
    else
    {
        return true;
    }
}

/// @brief Tests if two physicsObjects are colliding
///
///        - I have documentation/notes on this algorithm and math in my black notebook, pg57-59
/// @param physicsObject1 
/// @param physicsObject2 
/// @return Returns true if they are colliding, false otherwise
bool PhysicsEngine::isCollisionWithAngle(PhysicsObject* physicsObject1, PhysicsObject* physicsObject2)
{
    Point_f pos1 = physicsObject1->getCenterPos();
    Point_f pos2 = physicsObject2->getCenterPos();

    float halfWidth1  = physicsObject1->getWidth() / 2.0f;
    float halfHeight1 = physicsObject1->getHeight() / 2.0f;

    float halfWidth2  = physicsObject2->getWidth() / 2.0f;
    float halfHeight2 = physicsObject2->getHeight() / 2.0f;

    // Convert angles to radians
    float angle1 = physicsObject1->getAngle() * Constants::PI / 180.0f;
    float angle2 = physicsObject2->getAngle() * Constants::PI / 180.0f;

    // Local axes for each rectangle
    Point_f axes[4] = {
        { cos(angle1), sin(angle1) },
        { -sin(angle1), cos(angle1) },
        { cos(angle2), sin(angle2) },
        { -sin(angle2), cos(angle2) }
    };

    // Vector from object 1 to object 2
    Point_f centerDiff = {
        pos2.x - pos1.x,
        pos2.y - pos1.y
    };

    // Check overlap on each axis
    for (int i = 0; i < 4; i++)
    {
        Point_f axis = axes[i];

        // Project center distance onto axis
        float distance = fabs(
            centerDiff.x * axis.x +
            centerDiff.y * axis.y
        );

        // Calculate projection radius of rectangle 1
        float radius1 =
            halfWidth1 * fabs(cos(angle1) * axis.x + sin(angle1) * axis.y) +
            halfHeight1 * fabs(-sin(angle1) * axis.x + cos(angle1) * axis.y);

        // Calculate projection radius of rectangle 2
        float radius2 =
            halfWidth2 * fabs(cos(angle2) * axis.x + sin(angle2) * axis.y) +
            halfHeight2 * fabs(-sin(angle2) * axis.x + cos(angle2) * axis.y);

        // No overlap means no collision
        if (distance >= radius1 + radius2)
            return false;
    }

    return true;
}

/// @brief Tests if the given physicsObject is outside of physicsEngine's bounds
/// @param physicsObject 
/// @return Returns true if it is outside of bounds, false otherwise
bool PhysicsEngine::isCollisionWithBound(PhysicsObject* physicsObject)
{
    // TODO: Modify this to work on physicsObjects at an angle

    Point_f     pos         = physicsObject->getCenterPos();
    float       halfWidth   = physicsObject->getWidth() / 2.0;
    float       halfHeight  = physicsObject->getHeight() / 2.0;
    float       angle       = physicsObject->getAngle() * Constants::PI / 180.0f;

    // Project object radius onto the x & y axes
    float radiusX = halfWidth * fabs(cos(angle)) + halfHeight * fabs(sin(angle));
    float radiusY = halfWidth * fabs(sin(angle)) + halfHeight * fabs(cos(angle));

    float leftEdge = pos.x - radiusX;
    float rightEdge = pos.x + radiusX;
    float topEdge = pos.y - radiusY;
    float bottomEdge = pos.y + radiusY;

    if (leftEdge < mLeftBound ||
        rightEdge > mRightBound ||
        topEdge < mUpperBound ||
        bottomEdge > mLowerBound)
    {
        return true;
    }
    else
    {
        return false;
    }
}

/// @brief Creates contracts between all the physicsObjects that are colliding with eachother
/// @return Returns a vector of contracts between all the physicsObjects that are colliding with eachother
std::vector<Contract> PhysicsEngine::createContracts()
{
    std::vector<Contract> contracts;

    // Loop through all the physics Objects:
    for (int i = 0; i < (int)mPhysicsObjects.size(); i++)
    {
        // If this object collides with one of the boundries, create a contract for that:
        if (isCollisionWithBound(mPhysicsObjects[i]))
        {
            // Create bound contract:
            contracts.push_back(Contract(mPhysicsObjects[i]));
        }

        // Loop through all the objects that haven't had all their contracts created:
        // Which is just all the objects after i:
        for (int j = i + 1; j < (int)mPhysicsObjects.size(); j++)
        {
            // If there is a collision between the i and j physicsObjects, create a contract between them
            if (isCollisionWithAngle(mPhysicsObjects[i], mPhysicsObjects[j]))
            {
                // Create a contract:
                contracts.push_back(Contract(mPhysicsObjects[i], mPhysicsObjects[j]));
            }
        }
    }

    return contracts;
}

/// @brief Moves physicsObjects around to resolve all the given contracts. Note that this may create new collisions.
/// @param contracts 
void PhysicsEngine::resolveContracts(std::vector<Contract> contracts)
{
    for (int i = 0; i < (int)contracts.size(); i++)
    {
        if (contracts[i].mIsBoundContract)
        {
            resolveBoundCollision(contracts[i].mPhysicsObject1);
        }
        else
        {
            resolveCollision(contracts[i].mPhysicsObject1, contracts[i].mPhysicsObject2);
        }
    }
}

/// @brief Moves the two physicsObjects to resolve the collision between them
/// @param physicsObject1 
/// @param physicsObject2 
/// @return Returns false if there is no collision, and true otherwise.
bool PhysicsEngine::resolveCollision(PhysicsObject* physicsObject1, PhysicsObject* physicsObject2)
{
    // TODO: Modify this to work on physicsObjects that can be at an angle.
    /* Using Separating Axis Theorem (SAT) with Minimum Translation Vector (MTV)

    For convinience of reading, I have split it into several steps:
    1. Get the relevant data about the physicsObject
    2. Get the axes that the collision could be potentialy resolved through
    3. For every axis, calculate the overlap of the hitboxes projected onto that axis
    4. Save the axis with the smallest overlap
    5. Move the phyisicsObjects along the chosen axis to resolve the collision
    6. Deal with velocities - otherwise could have accelerations like gravity endlessly pushing into objects.
    */

    // -- -- --| Step 1. Get the relevant data about the physicsObject |-- -- --
    Point_f pos1 = physicsObject1->getCenterPos();
    Point_f pos2 = physicsObject2->getCenterPos();

    float halfWidth1  = physicsObject1->getWidth() / 2.0f;
    float halfHeight1 = physicsObject1->getHeight() / 2.0f;

    float halfWidth2  = physicsObject2->getWidth() / 2.0f;
    float halfHeight2 = physicsObject2->getHeight() / 2.0f;

    // Convert angles to radians
    float angle1 = physicsObject1->getAngle() * Constants::PI / 180.0f;
    float angle2 = physicsObject2->getAngle() * Constants::PI / 180.0f;
    
    // -- -- --| Step 2. Get the axes that the collision could be potentialy resolved through |-- -- --
    Point_f axes[4] = {
        { cos(angle1), sin(angle1) },
        { -sin(angle1), cos(angle1) },
        { cos(angle2), sin(angle2) },
        { -sin(angle2), cos(angle2) }
    };

    // -- -- --| Step 3. For every axis, calculate the overlap of the hitboxes projected onto that axis |-- -- --
    float smallestOverlap = std::numeric_limits<float>::infinity();
    Point_f axisWithSmallestOverlap = {0, 0};
    
    // Vector from object 1 to object 2
    Point_f centerDiff = {
        pos2.x - pos1.x,
        pos2.y - pos1.y
    };

    // Check overlap on each axis
    for (int i = 0; i < 4; i++)
    {
        Point_f axis = axes[i];

        // Project center distance onto axis
        float distance = fabs(
            centerDiff.x * axis.x +
            centerDiff.y * axis.y
        );

        // Calculate projection radius of rectangle 1
        float radius1 =
            halfWidth1 * fabs(cos(angle1) * axis.x + sin(angle1) * axis.y) +
            halfHeight1 * fabs(-sin(angle1) * axis.x + cos(angle1) * axis.y);

        // Calculate projection radius of rectangle 2
        float radius2 =
            halfWidth2 * fabs(cos(angle2) * axis.x + sin(angle2) * axis.y) +
            halfHeight2 * fabs(-sin(angle2) * axis.x + cos(angle2) * axis.y);
        
        float overlap = radius1 + radius2 - distance;

        // No overlap means no collision
        if (overlap <= 0)
            return false;

        // -- -- --| Step 4. Save the axis with the smallest overlap |-- -- --
        if (overlap < smallestOverlap)
        {
            smallestOverlap = overlap;
            axisWithSmallestOverlap = axis;
        }
    }

    // -- -- --| Step 5. Move the phyisicsObjects along the chosen axis to resolve the collision |-- -- --
    // Ensure axisWithSmallestOverlap points from Object 2 toward Object 1
    if (centerDiff.x * axisWithSmallestOverlap.x + centerDiff.y * axisWithSmallestOverlap.y > 0)
    {
        axisWithSmallestOverlap.x = -axisWithSmallestOverlap.x;
        axisWithSmallestOverlap.y = -axisWithSmallestOverlap.y;
    }

    Point_f movement1 = {
        (smallestOverlap / 2.0f) * axisWithSmallestOverlap.x,
        (smallestOverlap / 2.0f) * axisWithSmallestOverlap.y
    };
    Point_f movement2 = {
        movement1.x * -1,
        movement1.y * -1
    };
    physicsObject1->moveCenterPos(movement1.x, movement1.y);
    physicsObject2->moveCenterPos(movement2.x, movement2.y);

    float xVelocity1 = physicsObject1->getXVelocity();
    float yVelocity1 = physicsObject1->getYVelocity();
    float xVelocity2 = physicsObject2->getXVelocity();
    float yVelocity2 = physicsObject2->getYVelocity();

    // -- -- --| Step 6. Deal with velocities - otherwise could have accelerations like gravity endlessly pushing into objects. |-- -- --
    // We should also deal with velocities.
    // So we figure out how much the velocity of object1 is moving towards the collision
    float velocityIntoCollision1 = xVelocity1 * axisWithSmallestOverlap.x + yVelocity1 * axisWithSmallestOverlap.y;
    // If it is less than 0, then it is moving towards the collision in some way.
    if (velocityIntoCollision1 < 0.0f)
    {
        // Subtract the amount it is going into the collision
        physicsObject1->setXVelocity(xVelocity1 - velocityIntoCollision1 * axisWithSmallestOverlap.x);
        physicsObject1->setYVelocity(yVelocity1 - velocityIntoCollision1 * axisWithSmallestOverlap.y);
    }
    // Same math for object 2:
    float velocityIntoCollision2 = xVelocity2 * axisWithSmallestOverlap.x + yVelocity2 * axisWithSmallestOverlap.y;
    // If it is less than 0, then it is moving towards the collision in some way.
    if (velocityIntoCollision2 < 0.0f)
    {
        // Subtract the amount it is going into the collision
        physicsObject1->setXVelocity(xVelocity2 - velocityIntoCollision2 * axisWithSmallestOverlap.x);
        physicsObject1->setYVelocity(yVelocity2- velocityIntoCollision2 * axisWithSmallestOverlap.y);
    }

    // And since there was a collision to resolve, we return true
    return true;
}

void PhysicsEngine::resolveBoundCollision(PhysicsObject* physicsObject1)
{
    Point_f pos = physicsObject1->getCenterPos();
    float       halfWidth   = physicsObject1->getWidth() / 2.0;
    float       halfHeight  = physicsObject1->getHeight() / 2.0;
    float       angle       = physicsObject1->getAngle() * Constants::PI / 180.0f;

    // Project object radius onto the x & y axes
    float radiusX = halfWidth * fabs(cos(angle)) + halfHeight * fabs(sin(angle));
    float radiusY = halfWidth * fabs(sin(angle)) + halfHeight * fabs(cos(angle));

    float leftEdge = pos.x - radiusX;
    float rightEdge = pos.x + radiusX;
    float topEdge = pos.y - radiusY;
    float bottomEdge = pos.y + radiusY;

    if (leftEdge < mLeftBound)
    {
        physicsObject1->moveCenterPos(mLeftBound - leftEdge, 0.0f);
        if (physicsObject1->getXVelocity() < 0)
        {
            physicsObject1->setXVelocity(0);
        }
    }
    if (rightEdge > mRightBound)
    {
        physicsObject1->moveCenterPos(mRightBound - rightEdge, 0.0f);
        if (physicsObject1->getXVelocity() > 0)
        {
            physicsObject1->setXVelocity(0);
        }
    }
    if (topEdge < mUpperBound)
    {
        physicsObject1->moveCenterPos(0.0f, mUpperBound - topEdge);
        if (physicsObject1->getYVelocity() < 0)
        {
            physicsObject1->setYVelocity(0);
        }
    }
    if (bottomEdge > mLowerBound)
    {
        physicsObject1->moveCenterPos(0.0f, mLowerBound - bottomEdge);
        if (physicsObject1->getYVelocity() > 0)
        {
            physicsObject1->setYVelocity(0);
        }
    }

    // // Resolve lower bound collision:
    // if (pos.y + height / 2 > mLowerBound)
    // {
    //     physicsObject1->setYVelocity(0);
    //     physicsObject1->setCenterYPos(mLowerBound - physicsObject1->getHeight() / 2);
    // }
    // // Resolve upper bound collision:
    // if (pos.y - height / 2 < mUpperBound)
    // {
    //     physicsObject1->setYVelocity(0);
    //     physicsObject1->setCenterYPos(mUpperBound + height / 2);
    // }
    // // Resolve left bound collision:
    // if (pos.x - height / 2 < mLeftBound)
    // {
    //     physicsObject1->setXVelocity(0);
    //     physicsObject1->setCenterXPos(mLeftBound + height / 2);
    // }
    // // Resolve right bound collision:
    // if (pos.x + width / 2 > mRightBound)
    // {
    //     physicsObject1->setXVelocity(0);
    //     physicsObject1->setCenterXPos(mRightBound - width / 2);
    // }
}

/// @brief Frees all the physicsObjects in physicsEngine
void PhysicsEngine::free()
{
    // Loop through physics objects and free them:
    for (int i = 0; i < (int)mPhysicsObjects.size(); i++)
    {
        delete mPhysicsObjects[i];
        mPhysicsObjects[i] = nullptr;
    }
}

#pragma region getters & Setters
void PhysicsEngine::setGravity(float gravity)
{
    mGravity = gravity;
}

float PhysicsEngine::getGravity()
{
    return mGravity;
}

void PhysicsEngine::setLowerBound(int lowerBound)
{
    mLowerBound = lowerBound;
}

int PhysicsEngine::getLowerBound()
{
    return mLowerBound;
}

void PhysicsEngine::setUpperBound(int upperBound)
{
    mUpperBound = upperBound;
}

int PhysicsEngine::getUpperBound()
{
    return mUpperBound;
}

void PhysicsEngine::setRightBound(int rightBound)
{
    mRightBound = rightBound;
}

int PhysicsEngine::getRightBound()
{
    return mRightBound;
}

void PhysicsEngine::setLeftBound(int leftBound)
{
    mLeftBound = leftBound;
}

int PhysicsEngine::getLeftBound()
{
    return mLeftBound;
}
#pragma endregion

float getDistance(SDL_Point point1, SDL_Point point2)
{
    return std::hypot(point1.x - point2.x, point1.y - point2.y);
}

