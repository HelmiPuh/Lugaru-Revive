#ifndef _MOD_HPP_
#define _MOD_HPP_

namespace Mod
{
extern bool open;
extern bool god;
extern bool noclip;
extern float fov;
void init();
void limit();
void input();
void protect();
void fly(float dt);
void draw();
}

#endif
