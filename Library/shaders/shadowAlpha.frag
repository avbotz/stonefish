/*    
    Copyright (c) 2026 Patryk Cieslak. All rights reserved.

    This file is a part of Stonefish.

    Stonefish is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    Stonefish is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/

#version 330

in vec2 texCoord;

out vec4 fragColor;

uniform sampler2D texAlbedo;
uniform float alphaCutoff; //Minimum alpha of the texture for the surface to be drawn

void main()
{
	//Parts of the surface that are mostly transparent are not drawn
	if(texture(texAlbedo, texCoord).a < alphaCutoff)
		discard;
	fragColor = vec4(1.0);
}
