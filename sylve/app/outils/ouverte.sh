# Code 0 si la Sylve installée est ouverte (celles des copies de travail ne comptent pas)
powershell -NoProfile -Command 'if (Get-Process Sylve -ErrorAction SilentlyContinue | Where-Object { !$_.Path -or $_.Path -like "*\Programs\Sylve\*" }) { exit 0 } else { exit 1 }'
