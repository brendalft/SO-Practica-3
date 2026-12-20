
#include <iostream>
#include <fstream>
#include <string>
#include <vector>

using namespace std;

const int MEMORIA_TOTAL=2000;
const int UNIDAD=100;

struct Proceso {
    string nombre;
    int llegada;
    int memoria;
    int duracion;
    int finalizacion;
};

struct Particion {
    int inicio;
    string estado;
    int tamano;
    int fin;
};

string aTexto(int n) {
    string s="";

    if(n==0) return "0";
    while(n>0) {
        s=char('0'+n%10)+s;
        n=n/10;
    }

    return s;
}

int redondear(int memoria) {
    int unidades=(memoria+UNIDAD-1)/UNIDAD;
    return unidades*UNIDAD;
}

bool leerProcesos(string nombreFichero,vector<Proceso> &procesos) {
    ifstream f(nombreFichero.c_str());

    if(!f.is_open()) {
        return false;
    }

    Proceso p;
    int memoriaPedida;

    while(f>>p.nombre>>p.llegada>>memoriaPedida>>p.duracion) {
        p.memoria=redondear(memoriaPedida);
        p.finalizacion=-1;
        procesos.push_back(p);
    }

    f.close();
    return true;
}

int peorHueco(vector<Particion> &memoria,int necesita) {
    int pos=-1;
    for(int i=0;i<(int)memoria.size();i++) {
        if(memoria[i].estado=="hueco" && memoria[i].tamano>=necesita) {
            if(pos==-1 || memoria[i].tamano>memoria[pos].tamano) {
                pos=i;
            }
        }
    }
    return pos;
}

int mejorHueco(vector<Particion> &memoria,int necesita) {
    int pos=-1;
    for(int i=0;i<(int)memoria.size();i++) {
        if(memoria[i].estado=="hueco" && memoria[i].tamano>=necesita) {
            if(pos==-1 || memoria[i].tamano<memoria[pos].tamano) {
                pos=i;
            }
        }
    }
    return pos;
}

void asignar(vector<Particion> &memoria,int pos,Proceso &p,int instante) {
    int sobra=memoria[pos].tamano-p.memoria;

    memoria[pos].estado=p.nombre;
    memoria[pos].tamano=p.memoria;
    memoria[pos].fin=instante+p.duracion;

    if(sobra>0) {
        Particion hueco;
        hueco.inicio=memoria[pos].inicio+p.memoria;
        hueco.estado="hueco";
        hueco.tamano=sobra;
        hueco.fin=-1;
        memoria.insert(memoria.begin()+pos+1,hueco);
    }
}

bool liberar(vector<Particion> &memoria,int instante) {
    bool salio=false;
    for(int i=0;i<(int)memoria.size();i++) {
        if(memoria[i].estado!="hueco" && memoria[i].fin==instante) {
            memoria[i].estado="hueco";
            memoria[i].fin=-1;
            salio=true;
        }
    }
    return salio;
}

void unirHuecos(vector<Particion> &memoria) {
    int i=0;
    while(i<(int)memoria.size()-1) {
        if(memoria[i].estado=="hueco" && memoria[i+1].estado=="hueco") {
            memoria[i].tamano+=memoria[i+1].tamano;
            memoria.erase(memoria.begin()+i+1);
        } else {
            i++;
        }
    }
}

string lineaEstado(int instante,vector<Particion> &memoria) {
    string s=aTexto(instante);
    for(int i=0;i<(int)memoria.size();i++) {
        s+=" ["+aTexto(memoria[i].inicio)+" "+memoria[i].estado
             +" "+aTexto(memoria[i].tamano)+"]";
    }
    return s;
}

string dibujoTexto(vector<Particion> &memoria) {
    string s="";
    for(int i=0;i<(int)memoria.size();i++) {
        int ancho=(memoria[i].tamano/UNIDAD)*4-1;
        string nombre=memoria[i].estado;
        if((int)nombre.size()>ancho) {
            nombre=nombre.substr(0,ancho);
        }
        while((int)nombre.size()<ancho) {
            nombre+=" ";
        }
        s+="|"+nombre;
    }
    s+="|";
    return s;
}

string filaHTML(int instante,vector<Particion> &memoria) {
    string s="<p><b>Instante "+aTexto(instante)+"</b></p>\n<div class=\"barra\">\n";
    for(int i=0;i<(int)memoria.size();i++) {
        int porcentaje=memoria[i].tamano*100/MEMORIA_TOTAL;
        string clase="proceso";
        if(memoria[i].estado=="hueco") {
            clase="hueco";
        }
        s+="<div class=\""+clase+"\" style=\"width:"+aTexto(porcentaje)+"%\">"
             +memoria[i].estado+"<br>"+aTexto(memoria[i].tamano)
             +"<br><small>dir "+aTexto(memoria[i].inicio)+"</small></div>\n";
    }
    s+="</div>\n";
    return s;
}

void simular(int algoritmo,string ficheroProcesos) {
    vector<Proceso> procesos;
    if(!leerProcesos(ficheroProcesos,procesos)) {
        cout<<"No se puede abrir el fichero "<<ficheroProcesos<<endl;
        return;
    }

    ofstream salida("particiones.txt");
    ofstream html("grafico.html");
    if(!salida.is_open() || !html.is_open()) {
        cout<<"No se pueden crear los ficheros de salida"<<endl;
        return;
    }

    html<<"<html><head><meta charset=\"utf-8\"><title>Gestor de memoria</title>\n"
         <<"<style>\n"
         <<".barra { display:flex; width:100%; border:2px solid black; }\n"
         <<".barra div { box-sizing:border-box; text-align:center; border:1px solid black;"
         <<" padding:4px 0; overflow:hidden; font-size:13px; }\n"
         <<".proceso { background:#8ec5ff; }\n"
         <<".hueco { background:#e0e0e0; }\n"
         <<"</style></head><body>\n";
    if(algoritmo==1) {
        html<<"<h2>Gestion de memoria - Peor hueco</h2>\n";
    } else {
        html<<"<h2>Gestion de memoria - Mejor hueco</h2>\n";
    }

    vector<Particion> memoria;
    Particion inicial;
    inicial.inicio=0;
    inicial.estado="hueco";
    inicial.tamano=MEMORIA_TOTAL;
    inicial.fin=-1;
    memoria.push_back(inicial);

    vector<int> cola;
    int pendientes=0;

    for(int i=0;i<(int)procesos.size();i++) {
        if(procesos[i].memoria>MEMORIA_TOTAL) {
            cout<<"Proceso "<<procesos[i].nombre<<" descartado: pide "
                 <<procesos[i].memoria<<" y la memoria total es "<<MEMORIA_TOTAL<<endl;
        } else {
            pendientes++;
        }
    }

    cout<<endl;
    for(int instante=0;pendientes>0;instante++) {
        bool cambio=false;

        if(liberar(memoria,instante)) {
            cambio=true;
            pendientes=0;
        }
        unirHuecos(memoria);

        for(int i=0;i<(int)procesos.size();i++) {
            if(procesos[i].llegada==instante && procesos[i].memoria<=MEMORIA_TOTAL) {
                cola.push_back(i);
            }
        }

        int k=0;
        while(k<(int)cola.size()) {
            int p=cola[k];
            int pos;
            if(algoritmo==1) {
                pos=peorHueco(memoria,procesos[p].memoria);
            } else {
                pos=mejorHueco(memoria,procesos[p].memoria);
            }
            if(pos==-1) {
                k++;
            } else {
                asignar(memoria,pos,procesos[p],instante);
                procesos[p].finalizacion=instante+procesos[p].duracion;
                cola.erase(cola.begin()+k);
                cambio=true;
            }
        }

        if(cambio) {
            string linea=lineaEstado(instante,memoria);
            salida<<linea<<endl;
            cout<<"Instante "<<instante<<endl;
            cout<<dibujoTexto(memoria)<<endl;
            cout<<linea<<endl<<endl;
            html<<filaHTML(instante,memoria);
        }

        pendientes=0;
        for(int i=0;i<(int)procesos.size();i++) {
            if(procesos[i].memoria<=MEMORIA_TOTAL) {
                bool terminado=(procesos[i].finalizacion!=-1 && procesos[i].finalizacion<=instante);
                if(!terminado) {
                    pendientes++;
                }
            }
        }
    }

    html<<"</body></html>\n";
    salida.close();
    html.close();
    cout<<"Simulacion terminada. Resultado guardado en particiones.txt y grafico.html"<<endl;
}

int main() {
    int opcion=-1;
    while(opcion!=0) {
        cout<<endl;
        cout<<"GESTOR DE MEMORIA"<<endl;
        cout<<"1. Peor hueco"<<endl;
        cout<<"2. Mejor hueco"<<endl;
        cout<<"0. Salir"<<endl;
        cout<<"Opcion: ";
        cin>>opcion;

        if(opcion==1 || opcion==2) {
            string fichero;
            cout<<"Fichero de procesos: ";
            cin>>fichero;
            simular(opcion,fichero);
        } else if(opcion!=0) {
            cout<<"Opcion no valida"<<endl;
        }
    }
    return 0;
}
