from flask import Flask, render_template, request
import subprocess
import os

app = Flask(__name__, template_folder='.')

@app.route('/')
def index():
    # Flask szuka index.html w tym samym folderze
    return render_template('index.html')

@app.route('/move') # Usunęliśmy <key> z adresu
def move():
    # Pobieramy wartość 'key' z parametrów URL (?key=w)
    key = request.args.get('key')
    
    if key:
        print(f"Otrzymano klawisz: {key}")
        # Wywołujemy binarkę C++
        subprocess.run(["sudo", "./servo_exec", key])
        return "OK", 200
    
    return "Brak klawisza", 400

if __name__ == '__main__':
    app.run(host='0.0.0.0', port=5000, debug=True)