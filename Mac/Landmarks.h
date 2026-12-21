#pragma once
// Front-view scan landmarks in millimetres relative to (0,1.6,0).
// Separate eyelid heights matter for the older performer's hooded eyes.
struct Features {
    float x,eye,spacing,height,mouth,width;
    float blue;
};
static constexpr Features features[]={
    {-1,40,34.5,5.1,-38,25,0},
    {-1,19,33.5,5.2,-48,25,1},
    {-1,41,35,4.2,-30,24,.1},
    { 1,44,38,3.4,-40,31,.2}
};
