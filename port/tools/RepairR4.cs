// BT4 Windows migration, specifically for official R4 6.0 -> R5 2.0.
// Build with .NET Framework 4.8 csc and /r:System.IO.Compression.dll.
using System;
using System.IO;
using System.IO.Compression;
using System.Collections.Generic;
using System.Diagnostics;
using System.Net;
using System.Security.Cryptography;

class RepairR4 {
    const string Zip = "BT4decomp-windows-x64.zip";
    const string Url = "https://github.com/NauTaro/DBZ-BT4-Tag-Team-Decomp/releases/download/v0.1.40.0-R5.2/";
    const string Expected = "ca9670a9a5ffbbcdfb822ad201bcb25556f615ca750b242e2e82d8bd9f389ead";
    const string Before = "7f8afa325f148733d98ac7f7a3f05cb8d79431329f44d0f0293131ce7b67ec98";
    const string After = "aba90d9494d41676fd2ab6aed5f1b8c517602eb3090938743f7b080ba7b623eb";
    static string root = AppDomain.CurrentDomain.BaseDirectory;
    static string Hash(Stream s) {
        using(var sha=SHA256.Create()) return BitConverter.ToString(sha.ComputeHash(s)).Replace("-","").ToLowerInvariant();
    }
    static string HashFile(string path) {using(var f=File.OpenRead(path)) return Hash(f);}
    static void Check(bool ok,string why) {if(!ok) throw new IOException(why);}
    static void NoLinks(string path) {
        for(string p=path;p!=null;p=Path.GetDirectoryName(p)){
            if(File.Exists(p)||Directory.Exists(p))
                Check((File.GetAttributes(p)&FileAttributes.ReparsePoint)==0,"Ruta enlazada. Usa una carpeta local: "+p);
            if(String.Equals(p.TrimEnd('\\'),root.TrimEnd('\\'),StringComparison.OrdinalIgnoreCase)) break;
        }
    }
    static FileStream Package() {
        foreach(string p in new[]{Path.Combine(root,"update",Zip),Path.Combine(root,Zip),Path.Combine(root,"update","R52-"+Zip)}){
            if(!File.Exists(p))continue;
            NoLinks(p);
            Console.WriteLine("Verificando "+p);
            var f=File.OpenRead(p);
            if(Hash(f)==Expected){f.Position=0;return f;}
            f.Dispose();
            Console.WriteLine("El ZIP no coincide. Se conserva sin utilizarlo.");
        }
        Console.Write("Falta el ZIP completo. Descargar 793 MB de GitHub una vez? [S/N] ");
        Check(String.Equals(Console.ReadLine(),"S",StringComparison.OrdinalIgnoreCase),"Descarga cancelada.");
        var folder=Path.Combine(root,"update");
        NoLinks(folder);
        Directory.CreateDirectory(folder);
        var temp=Path.Combine(folder,Guid.NewGuid().ToString("N")+".part");
        ServicePointManager.SecurityProtocol=SecurityProtocolType.Tls12;
        using(var client=new WebClient()) {
            Console.WriteLine("Descargando el paquete completo...");
            client.DownloadFile(Url+Zip,temp);
        }
        var dest=Path.Combine(folder,"R52-"+Zip);
        if(File.Exists(dest))dest=temp+".zip";
        File.Move(temp,dest);
        var stream=File.OpenRead(dest);
        Check(Hash(stream)==Expected,"Descarga invalida. No se aplico.");
        stream.Position=0;
        return stream;
    }
    static void Closed() {
        foreach(var name in new[]{"BT4decomp","BT4decomp-setup"})
            Check(Process.GetProcessesByName(name).Length==0,"Cerra el juego y el instalador antes de seguir.");
    }
    static void Run() {
        Closed();
        var exe=Path.Combine(root,"BT4decomp.exe");
        NoLinks(exe);
        Check(File.Exists(exe),"Copia este reparador al lado de BT4decomp.exe.");
        string current=HashFile(exe);
        if(current==After){Console.WriteLine("Ya tenes el ejecutable R5 2.0. No se hicieron cambios.");return;}
        Check(current==Before,"Solo sirve para la R4 6.0 oficial de Windows x64.");
        using(var stream=Package())
        using(var zip=new ZipArchive(stream,ZipArchiveMode.Read)){
            var work=Path.Combine(root,"update","respaldo-"+Guid.NewGuid().ToString("N").Substring(0,10));
            NoLinks(work);
            var stage=Path.Combine(work,"nuevo");
            var backup=Path.Combine(work,"original");
            Directory.CreateDirectory(stage);
            var files=new List<string>();
            var changed=new List<string>();
            Console.WriteLine("Preparando archivos. No cierres esta ventana.");
            foreach(var item in zip.Entries){
                string n=item.FullName;
                Check(n.StartsWith("BT4decomp/",StringComparison.Ordinal),"Carpeta inesperada.");
                string rel=n.Substring(10).Replace('/','\\');
                Check(!Path.IsPathRooted(rel)&&!rel.Contains("..")&&!rel.Contains(":"),"Ruta incorrecta.");
                if(rel.Length==0||rel.EndsWith("\\"))continue;
                string path=Path.Combine(root,rel);
                NoLinks(path);
                Check(!Directory.Exists(path),"Hay una carpeta en lugar de un archivo: "+path);
                if(File.Exists(path)){
                    if(rel.StartsWith("mods\\",StringComparison.OrdinalIgnoreCase)||rel=="fonts\\fonts.tsv")continue;
                    using(var input=item.Open()) if(Hash(input)==HashFile(path))continue;
                }
                string dest=Path.Combine(stage,rel);
                Directory.CreateDirectory(Path.GetDirectoryName(dest));
                using(var input=item.Open())using(var output=File.Create(dest))input.CopyTo(output);
                files.Add(rel);
            }
            Check(files.Remove("BT4decomp.exe")&&HashFile(Path.Combine(stage,"BT4decomp.exe"))==After,"Ejecutable incorrecto.");
            files.Add("BT4decomp.exe");
            File.WriteAllLines(Path.Combine(work,"archivos.txt"),files);
            Console.WriteLine("Respaldo en "+work);
            Closed();
            try {
                foreach(var rel in files){
                    string path=Path.Combine(root,rel), saved=Path.Combine(backup,rel);
                    Directory.CreateDirectory(Path.GetDirectoryName(path));
                    if(File.Exists(path)){
                        Directory.CreateDirectory(Path.GetDirectoryName(saved));
                        File.Move(path,saved);
                    }
                    changed.Add(rel);
                    File.Move(Path.Combine(stage,rel),path);
                }
                Check(HashFile(exe)==After,"Fallo la verificacion final.");
            } catch {
                changed.Reverse();
                foreach(var rel in changed){
                    string path=Path.Combine(root,rel),saved=Path.Combine(backup,rel);
                    try {
                        if(File.Exists(path))File.Move(path,Path.Combine(stage,rel));
                        if(File.Exists(saved))File.Move(saved,path);
                    } catch(Exception err){Console.WriteLine("Restaurar desde el respaldo: "+rel+" "+err.Message);}
                }
                throw;
            }
            Console.WriteLine("R5 2.0 instalada. Abri BT4decomp.exe.");
        }
    }
    static int Main(){
        int result=0;
        try{Run();}catch(Exception e){Console.WriteLine("ERROR: "+e.Message);result=1;}
        if(!Console.IsInputRedirected){Console.WriteLine("Presiona Enter para salir.");Console.ReadLine();}
        return result;
    }
}
