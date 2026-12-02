#include <iostream>
#include <string>
using namespace std;

// ==========================================
// CLASE: NEBULOSAS
// ==========================================


class Nebulosas {
private:
    string nombre;
    string color;
    double tamano;
    int peligrosidad;

public:
    Nebulosas(string nombre, string color, double tamano, int peligrosidad) {
        this->nombre = nombre;
        this->color = color;
        this->tamano = tamano;
        this->peligrosidad = peligrosidad;
    }

    string getNombre() { return nombre; }
    string getColor() { return color; }
    double getTamano() { return tamano; }
    int getPeligrosidad() { return peligrosidad; }

    void setNombre(string nombre) { this->nombre = nombre; }
    void setColor(string color) { this->color = color; }
    void setTamano(double tamano) { this->tamano = tamano; }
    void setPeligrosidad(int peligrosidad) {
        this->peligrosidad = peligrosidad;
    }
};


// ==========================================
// CLASE: ESTACION CENTRAL
// ==========================================

class EstacionCentral {
private:
    string nombre;
    int capacidad;
    double energia;
    int nivelSeguridad;

public:
    EstacionCentral(string nombre, int capacidad, double energia, int nivelSeguridad) {
        this->nombre = nombre;
        this->capacidad = capacidad;
        this->energia = energia;
        this->nivelSeguridad = nivelSeguridad;
    }

    string getNombre() { return nombre; }
    int getCapacidad() { return capacidad; }
    double getEnergia() { return energia; }
    int getNivelSeguridad() { return nivelSeguridad; }

    void setNombre(string nombre) { this->nombre = nombre; }
    void setCapacidad(int capacidad) { this->capacidad = capacidad; }
    void setEnergia(double energia) { this->energia = energia; }
    void setNivelSeguridad(int nivelSeguridad) {
        this->nivelSeguridad = nivelSeguridad;
    }
};


// ==========================================
// CLASE: ESCUDO ORBITAL
// ==========================================

class EscudoOrbital {
private:
    int resistencia;
    int nivel;
    bool estado;
    double alcance;

public:
    EscudoOrbital(int resistencia, int nivel, bool estado, double alcance) {
        this->resistencia = resistencia;
        this->nivel = nivel;
        this->estado = estado;
        this->alcance = alcance;
    }

    int getResistencia() { return resistencia; }
    int getNivel() { return nivel; }
    bool getEstado() { return estado; }
    double getAlcance() { return alcance; }

    void setResistencia(int resistencia) {
        this->resistencia = resistencia;
    }

    void setNivel(int nivel) { this->nivel = nivel; }
    void setEstado(bool estado) { this->estado = estado; }
    void setAlcance(double alcance) { this->alcance = alcance; }
};


// ==========================================
// CLASE: ASTEROIDES
// ==========================================

class Asteroides {
private:
    double tamano;
    double velocidad;
    string direccion;
    double masa;

public:
    Asteroides(double tamano, double velocidad, string direccion, double masa) {
        this->tamano = tamano;
        this->velocidad = velocidad;
        this->direccion = direccion;
        this->masa = masa;
    }

    double getTamano() { return tamano; }
    double getVelocidad() { return velocidad; }
    string getDireccion() { return direccion; }
    double getMasa() { return masa; }

    void setTamano(double tamano) { this->tamano = tamano; }
    void setVelocidad(double velocidad) { this->velocidad = velocidad; }
    void setDireccion(string direccion) {
        this->direccion = direccion;
    }
    void setMasa(double masa) { this->masa = masa; }
};


// ==========================================
// CLASE: PERSONAJE
// ==========================================

class Personaje {
private:
    string nombre;
    string especie;
    int vida;
    double energia;
    double velocidad;

    public:
    Personaje(string nombre, string especie, int vida, double energia, double velocidad) {
        this->nombre = nombre;
        this->especie = especie;
        this->vida = vida;
        this->energia = energia;
        this->velocidad = velocidad;
    }

    string getNombre() { return nombre; }
    string getEspecie() { return especie; }
    int getVida() { return vida; }
    double getEnergia() { return energia; }
    double getVelocidad() { return velocidad; }

    void setNombre(string nombre) { this->nombre = nombre; }
    void setEspecie(string especie) { this->especie = especie; }
    void setVida(int vida) { this->vida = vida; }
    void setEnergia(double energia) { this->energia = energia; }
    void setVelocidad(double velocidad) {
        this->velocidad = velocidad;
    }
};
