# geode-mods para Android 32/64 bits y iOS — PASOS

El mod Draw Divide de matcool (mat.draw-divide v1.2.2) hoy solo existe para
Windows. Este port lo lleva a Android 32/64 bits y a iOS para Geode 6.1.0 /
GD 2.2091. Solo cambia una cosa del código: cómo se lee la frecuencia de
la pantalla (en Windows usa una función de Windows; en Android se lee con
JNI y en iOS se usa 60). El resto del mod es igual. El camino de Windows
no se toca.
