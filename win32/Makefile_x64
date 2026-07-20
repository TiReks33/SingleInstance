# output name
OUTPUT = single_instance

# sources
SRC += single_instance.c

# extern libs
EXT_O += count_time.lib strings_vector.lib

# compiler flags
CC_FLAGS  = -g -O0 -I. -I../common -fdata-sections 
CC_FLAGS += -ffunction-sections -Wl,--gc-sections 
CC_FLAGS += -Wall -Wmissing-field-initializers -Wsign-compare
CC_FLAGS += -Wmissing-parameter-type -Wold-style-declaration
CC_FLAGS += -Woverride-init -Wtype-limits -Wuninitialized
CC_FLAGS += -Wcast-align -Wno-format -D_USE_MATH_DEFINES
CC_FLAGS += -Wl,-Bstatic -pthread # -pthread  -DHAVE_STRUCT_TIMESPEC --std=gnu99

#hide cmd window (mingw)
CC_FLAGS += -mwindows # removes cmd window
#

#min. windows version(WS03) flag
CC_FLAGS += -D_WIN32_WINNT=0x0502 -D_WIN32_WINDOWS=0x0502 -DWINVER=0x0502
#

# linker flags 
LD_FLAGS  =

# tools
CC = x86_64-w64-mingw32-gcc
AS = cc
LD = ld
OBC = objcopy
OBD = objdump
NM = nm
SIZE = size
RM = rm
ECHO = echo

# sources converted to objs
OBJ = $(SRC:%.c=%.o)

# generate elf and bin
all: $(OUTPUT).exe size

# generate elf file from objs
$(OUTPUT).exe: $(OBJ)
	@ $(ECHO) ---------------------    Linking   ---------------------
	$(CC) $(CC_FLAGS) $(EXT_O) $(OBJ) --output $@ $(LD_FLAGS) 


# show size information
size: $(OUTPUT).exe
	@ $(ECHO) --------------------- Section size ---------------------
	$(SIZE) $(OUTPUT).exe

# compile all sources
%.o : %.c
	@ $(ECHO) --------------------- Compiling $< ---------------------
	$(CC) -c $(CC_FLAGS) $< -o $@

# cleanser xD
clean:
	$(RM) -f $(OBJ) $(OUTPUT).exe



