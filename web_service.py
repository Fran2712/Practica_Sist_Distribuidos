# python3 web_service.py
# pip install flask
from flask import Flask, request
from datetime import datetime

app = Flask(__name__)

@app.route('/time', methods=["POST"])
def get_time():
    try:
        current_time = datetime.now().strftime("%d/%m/%Y %H:%M:%S")
        return {"current_time": current_time}, 200
    except Exception as e:
       return {"error": str(e)}, 415

app.run(debug=False, host="0.0.0.0", port="5000")