#   make        -> cria obj/ e compila tudo
#   make run    -> compila e executa
#   make clean  -> remove obj/ e o executavel

CXX      = g++
CXXFLAGS = -std=c++17 -Wall -O2 -I include
TARGET   = spaceinvaders.exe
SRC      = src
INC      = include
OBJ      = obj

all: $(OBJ) $(TARGET)

# Cria a pasta obj/ se nao existir
$(OBJ):
	if not exist $(OBJ) mkdir $(OBJ)

$(TARGET): $(OBJ)/main.o $(OBJ)/Terminal.o $(OBJ)/Renderer.o $(OBJ)/StarField.o \
           $(OBJ)/Bullet.o $(OBJ)/Enemy.o $(OBJ)/Ship.o \
           $(OBJ)/BulletManager.o $(OBJ)/EnemyWave.o $(OBJ)/Game.o
	$(CXX) $(CXXFLAGS) -o $(TARGET) \
		$(OBJ)/main.o $(OBJ)/Terminal.o $(OBJ)/Renderer.o $(OBJ)/StarField.o \
		$(OBJ)/Bullet.o $(OBJ)/Enemy.o $(OBJ)/Ship.o \
		$(OBJ)/BulletManager.o $(OBJ)/EnemyWave.o $(OBJ)/Game.o

$(OBJ)/main.o: $(SRC)/main.cpp $(INC)/Terminal.h $(INC)/Game.h
	$(CXX) $(CXXFLAGS) -c $(SRC)/main.cpp -o $(OBJ)/main.o

$(OBJ)/Terminal.o: $(SRC)/Terminal.cpp $(INC)/Terminal.h
	$(CXX) $(CXXFLAGS) -c $(SRC)/Terminal.cpp -o $(OBJ)/Terminal.o

$(OBJ)/Renderer.o: $(SRC)/Renderer.cpp $(INC)/Renderer.h $(INC)/constants.h
	$(CXX) $(CXXFLAGS) -c $(SRC)/Renderer.cpp -o $(OBJ)/Renderer.o

$(OBJ)/StarField.o: $(SRC)/StarField.cpp $(INC)/StarField.h $(INC)/Renderer.h $(INC)/constants.h
	$(CXX) $(CXXFLAGS) -c $(SRC)/StarField.cpp -o $(OBJ)/StarField.o

$(OBJ)/Bullet.o: $(SRC)/Bullet.cpp $(INC)/Bullet.h $(INC)/Renderer.h $(INC)/constants.h
	$(CXX) $(CXXFLAGS) -c $(SRC)/Bullet.cpp -o $(OBJ)/Bullet.o

$(OBJ)/Enemy.o: $(SRC)/Enemy.cpp $(INC)/Enemy.h $(INC)/Renderer.h $(INC)/constants.h
	$(CXX) $(CXXFLAGS) -c $(SRC)/Enemy.cpp -o $(OBJ)/Enemy.o

$(OBJ)/Ship.o: $(SRC)/Ship.cpp $(INC)/Ship.h $(INC)/Renderer.h $(INC)/constants.h
	$(CXX) $(CXXFLAGS) -c $(SRC)/Ship.cpp -o $(OBJ)/Ship.o

$(OBJ)/BulletManager.o: $(SRC)/BulletManager.cpp $(INC)/BulletManager.h $(INC)/Bullet.h $(INC)/Renderer.h $(INC)/constants.h
	$(CXX) $(CXXFLAGS) -c $(SRC)/BulletManager.cpp -o $(OBJ)/BulletManager.o

$(OBJ)/EnemyWave.o: $(SRC)/EnemyWave.cpp $(INC)/EnemyWave.h $(INC)/Enemy.h $(INC)/Renderer.h $(INC)/constants.h
	$(CXX) $(CXXFLAGS) -c $(SRC)/EnemyWave.cpp -o $(OBJ)/EnemyWave.o

$(OBJ)/Game.o: $(SRC)/Game.cpp $(INC)/Game.h $(INC)/Ship.h $(INC)/EnemyWave.h \
               $(INC)/BulletManager.h $(INC)/StarField.h $(INC)/Renderer.h \
               $(INC)/Terminal.h $(INC)/constants.h
	$(CXX) $(CXXFLAGS) -c $(SRC)/Game.cpp -o $(OBJ)/Game.o

run: all
	$(TARGET)

clean:
	if exist $(OBJ) rmdir /S /Q $(OBJ)
	if exist $(TARGET) del /Q $(TARGET)