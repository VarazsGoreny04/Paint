Paint
=====

Caution
-------
This application is really inefficient! It is CPU heavy even for small images. Above 50×50 pixels it is basically useless and is lagging all the time.

The job
-------
I wanted to have a 2D UI that is native in *C* or *C++* (fast languages) and I can integrate it in some of my other projects.

I was fairly familiar with *OpenGL* to know that I will be able to make this app, so I went with it and here is the result...

Implementation
--------------
The project contains a **SceneObject** abstract class to easily create custom 2D UI elements. Text rendering has not yet been implemented!

Predefined **SceneObject** elements:
- **Square**
- **Circle**
- **Canvas**

With the help of *Dear ImGui* the user can perform the following things:
- Read the tutorial to the application
- Resize and clear the image
- Change the brush properties
- Manage the save and load file properties
