#ifndef GL_TRANSPARENCY_H
#define GL_TRANSPARENCY_H
/* drv.h supplies the private driver types. */
void GLQueueTransparent(br_renderer* renderer, const struct v11group* group, const shader_data_model* model, int bucket);
void GLFlushTransparent(br_renderer* renderer);
void GLFreeTransparent(br_renderer* renderer);
#endif
